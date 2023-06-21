BINDIR := _build
SRC := $(shell find src/ -name '*.c' | sort)
SRCSUBDIRS := $(shell find src/ -type d -printf '%P\n')
MANUAL := MANUAL.txt CHANGELOG.txt
OBJ = $(SRC:src/%.c=$(OBJDIR)/%.o)
DEPFILES := $(SRC:src/%.c=_build/obj/deps/%.dep)

DEBUGGER = gdb -ex
CWARNINGS = -Wall -Wwrite-strings -Wcast-qual -Wcast-function-type -Wno-format-truncation -Wno-format-overflow -Wno-maybe-uninitialized -Wno-alloc-size-larger-than
ifeq ($(firstword $(shell $(CC) -v 2>& 1)),clang)
	CWARNINGS += -Wno-cast-function-type-strict -Wno-unknown-warning-option
endif
CFLAGS = -std=gnu11 $(CWARNINGS)
DEPFLAGS = -MT '$$(OBJDIR)/$(1).o' -MMD -MP -MF '_build/obj/deps/$(1).dep'
LDLIBS = -lm

MAKECMDGOALS := $(if $(filter backtrace valgrind,$(MAKECMDGOALS)),debug) $(MAKECMDGOALS)
ifneq (debug,$(filter debug,$(MAKECMDGOALS)))
	OBJDIR = _build/obj/release
	CPPFLAGS += -D NDEBUG
	CFLAGS += -O2
else
	BINDIR = _build/debug
	OBJDIR = _build/obj/debug
	CFLAGS += -Og -g
endif

INSTALL_PREFIX = /usr/local
INSTALL_BINPATH = $(INSTALL_PREFIX)/bin/gengraph
INSTALL_DATAPATH = $(INSTALL_PREFIX)/share/gengraph/
INSTALL_DOCPATH = $(INSTALL_PREFIX)/share/doc/gengraph/

shEsc = $(1)='$(subst ','\'',$($(1)))'

.PHONY: all release debug bin doc doc-html doc-pdf clean run backtrace valgrind merge split install uninstall

.SILENT:

all: release doc-html

release debug: bin
bin: $(BINDIR)/gengraph $(MANUAL:%=$(BINDIR)/%)

doc: doc-html doc-pdf
doc-html: _build/gengraph.html
doc-pdf: _build/gengraph.pdf

clean:
	echo "Removing directory _build/..."
	$(RM) -r _build

split: _build/tools/gengraph_c-split
	./$<
split-all: _build/tools/gengraph_c-compile split
	./$< $(MAKE) -$(MAKEFLAGS) CC='$(CC) -fdiagnostics-color'
split-debug: _build/tools/gengraph_c-compile split
	./$< $(MAKE) -$(MAKEFLAGS) debug CC='$(CC) -fdiagnostics-color'

$(BINDIR)/gengraph: $(OBJ) _build/tools/dependencies | $(BINDIR)/
	echo 'Linking... Command is: $(LINK.o) $(OBJDIR)/**.o $(LDLIBS) -o $@'
	$(LINK.o) `_build/tools/dependencies --libs` $(OBJ) $(LDLIBS) -o $@

$(BINDIR)/%.txt: %.txt | $(BINDIR)/
	echo "Copying $<..."
	cp -f $< $@

_build/gengraph.html: _build/tools/generate-html-manual tools/manual-template.html $(MANUAL) | _build/
	echo "Generating $@..."
	./$^ > $@

_build/gengraph_base.pdf: _build/gengraph.html
	echo "Generating $@ from $<..."
	chromium --headless --disable-gpu --run-all-compositor-stages-before-draw --print-to-pdf-no-header --print-to-pdf=$@ $< 2> /dev/null ||
		echo ">> Failed. Is Chromium installed?"
_build/gengraph.pdf: _build/gengraph_base.pdf
	echo "Compressing $< into $@..."
	title=`head -1 MANUAL.txt` && title=$${title%% [–(]*}
	gs -q -sDEVICE=pdfwrite -dNOPAUSE -dBATCH -sOutputFile=$@ -c "[ /Title ($$title) /DOCINFO pdfmark" -f $<

_build/tools/generate-html-manual: CFLAGS += -iquote src
_build/tools/generate-html-manual: $(OBJDIR)/manual_parsing.o
_build/tools/%: tools/%.c | _build/tools/
	echo "Compiling $@... Command is: $(LINK.c) $^ $(LDLIBS) -o $@"
	$(LINK.c) $^ $(LDLIBS) -o $@

$(BINDIR)/ _build/tools/ $(OBJDIR)/ _build/obj/deps/ $(SRCSUBDIRS:%=$(OBJDIR)/%/) $(SRCSUBDIRS:%=_build/obj/deps/%/):
	echo "Creating directory $@..."
	mkdir -p $@

include $(wildcard $(DEPFILES))

.SECONDEXPANSION:

$(OBJDIR)/obj-start: | $(OBJDIR)/
	echo 'Compilation command is: $(COMPILE.c) -o $(OBJDIR)/**.o '$(call DEPFLAGS,**)' $(OBJDIR)/**.o'
	touch $@
.INTERMEDIATE: $(OBJDIR)/obj-start

$(OBJDIR)/%.o: src/%.c _build/tools/dependencies | $$(dir $(OBJDIR)/%.o) $$(dir _build/obj/deps/%.dep) $(OBJDIR)/obj-start
	echo "Compiling $<..."
	$(COMPILE.c) `_build/tools/dependencies --cflags` $(OUTPUT_OPTION) $(call DEPFLAGS,$*) $<

.ONESHELL:

run: bin
	$(call shEsc,args); if [ ! "$$args" ]; then echo -n "Args: " && args=`head -1`; fi
	echo "$$args" | xargs $(BINDIR)/gengraph

backtrace: debug
	$(call shEsc,args); if [ ! "$$args" ]; then echo -n "Args: " && args=`head -1`; fi
	echo 'Debugging command: $(DEBUGGER) "run '"$$args"'" $(lastword $(DEBUGGER)) bt $(BINDIR)/gengraph < /dev/null'
	$(DEBUGGER) "run $$args" $(lastword $(DEBUGGER)) bt $(BINDIR)/gengraph < /dev/null

valgrind: debug
	$(call shEsc,args); if [ ! "$$args" ]; then echo -n "Args: " && args=`head -1`; fi
	echo "$$args" | xargs valgrind $(BINDIR)/gengraph

merge:
	echo "Merging src/*.h, src/*.c, src/*/*.h, src/*/*.c, $(MANUAL) into gengraph.c..."
	exec 3> gengraph.c
	for file in src/*.h src/*.c src/*/*.h src/*/*.c; do
		(echo "/////-- $$file"; echo) >& 3
		cat "$$file" >& 3
		(echo; echo) >& 3
	done
	for file in $(MANUAL); do
		echo "/*****-- $$file" >& 3
		echo >& 3
		cat "$$file" >& 3
		(echo; echo) >& 3
	done
	echo "--*****/" >& 3
	exec 3>& -
	echo "Done."

install: SHELL := bash
install: all
	function confirm {
		echo -n "$$1 [y/N] "
		answer=`head -1`
		echo
		[ "$$answer" = y -o "$$answer" = Y -o "$$answer" = o -o "$$answer" = O ]
	}
	function cEsc {
		str="$${1//\\/\\\\}"
		echo "$${str//\"/\\\"}"
	}
	$(call shEsc,INSTALL_BINPATH) $(call shEsc,INSTALL_DATAPATH) $(call shEsc,INSTALL_DOCPATH)
	$(call shEsc,DESTDIR) PWD='$(subst ','\'',$(CURDIR))'
	[ "$$DESTDIR" ] && DESTDIR="$$DESTDIR"/
	echo
	if [ ! "$(if $(INSTALL_USE_RELATIVE),y,)" -a \( "$${INSTALL_BINPATH:0:1}" != / -o "$${INSTALL_DATAPATH:0:1}" != / -o "$${INSTALL_DOCPATH:0:1}" != / \) ]; then
		echo "Some of your installation paths seem not to be absolute."
		if confirm "Do you want them to be prepended with \$$PWD?"; then
			[ "$${INSTALL_BINPATH:0:1}" = "/" ] || INSTALL_BINPATH="$$PWD/$$INSTALL_BINPATH"
			[ "$${INSTALL_DATAPATH:0:1}" = "/" ] || INSTALL_DATAPATH="$$PWD/$$INSTALL_DATAPATH"
			[ "$${INSTALL_DOCPATH:0:1}" = "/" ] || INSTALL_DOCPATH="$$PWD/$$INSTALL_DOCPATH"
		fi
	fi
	LANG_1=$${LANG%%.*} LANG_2=$${LANG%%_*}
	DOC_FILES=_build/gengraph.html
	for file in README.md LICENSE.md; do
		file1="$${file%.*}.$$LANG_1.$${file##*.}"
		file2="$${file%.*}.$$LANG_2.$${file##*.}"
		if [ -f "$$file1" ]; then
			DOC_FILES="$$DOC_FILES $$file1"
		elif [ -f "$$file2" ]; then
			DOC_FILES="$$DOC_FILES $$file2"
		else
			DOC_FILES="$$DOC_FILES $$file"
		fi
	done
	echo "Installation configuration:"
	echo "   _build/gengraph --> $$DESTDIR$$INSTALL_BINPATH"
	echo "   Data ($(MANUAL)) --> $$DESTDIR$$INSTALL_DATAPATH"
	echo "   Documentation ($$DOC_FILES) --> $$DESTDIR$$INSTALL_DOCPATH"
	echo "   Use relative paths from program: $(if $(INSTALL_USE_RELATIVE),yes,no)"
	if confirm "Proceed?"; then
		echo "Linking the program with the configuration..."
		mkdir -p "`dirname "$$DESTDIR$$INSTALL_BINPATH"`" &&
			binDir=`dirname $$INSTALL_BINPATH` &&
			pathToRoot=`realpath --relative-to="$$DESTDIR$$binDir" "$(if $(DESTDIR),$$DESTDIR,.)"` &&
			ESC_PATHTOROOT=`cEsc "$$pathToRoot"` &&
			ESC_BINPATH=`cEsc "$$INSTALL_BINPATH"` ESC_DATAPATH=`cEsc "$$INSTALL_DATAPATH"` ESC_DOCPATH=`cEsc "$$INSTALL_DOCPATH"` &&
			echo "char const * PATH_TO_ROOT = \"$$ESC_PATHTOROOT\"," \
				"* BIN_PATH = \"$$ESC_BINPATH\", * DATA_PATH = \"$$ESC_DATAPATH\", * DOC_PATH = \"$$ESC_DOCPATH\";" \
				"_Bool PATHS_ARE_RELATIVE = $(if $(INSTALL_USE_RELATIVE),1,0);" |
				$(LINK.c) $(filter-out $(OBJDIR)/stdpaths.o,$(OBJ)) -x c - $(LDLIBS) `_build/tools/dependencies --libs` -o "$$DESTDIR$$INSTALL_BINPATH"
		echo "Creating directories and copying files..."
		mkdir -p "$$DESTDIR$$INSTALL_DATAPATH" &&
			cp $(MANUAL) "$$DESTDIR$$INSTALL_DATAPATH"
		mkdir -p "$$DESTDIR$$INSTALL_DOCPATH" &&
			cp $$DOC_FILES "$$DESTDIR$$INSTALL_DOCPATH"
		echo "Done."
	else
		echo "Please set the directories you want with a command such as one of these:"
		echo "   make install INSTALL_PREFIX=/usr"
		echo "   make install DESTDIR=gengraph_portable INSTALL_USE_RELATIVE=yes_please INSTALL_PREFIX=."
		echo "   make install DESTDIR=gengraph_portable INSTALL_USE_RELATIVE=oh_yes_again \\"
		echo "      INSTALL_BINPATH=gengraph INSTALL_DATAPATH=. INSTALL_DOCPATH=."
		echo "   make install DESTDIR=some_other_root"
	fi
	echo

uninstall:
	$(call shEsc,INSTALL_BINPATH) $(call shEsc,INSTALL_DATAPATH) $(call shEsc,INSTALL_DOCPATH)
	$(call shEsc,DESTDIR)
	[ "$$DESTDIR" ] && DESTDIR="$$DESTDIR"/
	echo
	echo "Uninstallation configuration:"
	echo "   Remove $$DESTDIR$$INSTALL_BINPATH"
	echo "   Remove directory $$DESTDIR$$INSTALL_DATAPATH"
	echo "   Remove directory $$DESTDIR$$INSTALL_DOCPATH"
	echo -n "Proceed [y/N]? "
	confirm=`head -1`
	echo
	if [ "$$confirm" = y -o "$$confirm" = Y -o "$$confirm" = o -o "$$confirm" = O ]; then
		$(RM) "$$DESTDIR$$INSTALL_BINPATH"
		$(RM) -r "$$DESTDIR$$INSTALL_DATAPATH"
		$(RM) -r "$$DESTDIR$$INSTALL_DOCPATH"
		echo "Done."
	else
		echo "Please set the directories you want with a command such as:"
		echo "   make uninstall INSTALL_PREFIX=/usr"
	fi
	echo
