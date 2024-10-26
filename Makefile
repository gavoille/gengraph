BINDIR := _build
SRC := $(shell find src -name '*.c' | sort)
SRCSUBDIRS := $(shell cd src/ && find * -type d)
CLIH_SRC := $(wildcard src/clih/*.c)
MANUAL := MANUAL.txt CHANGELOG.txt
DEPFILES := $(SRC:src/%.c=_build/obj/deps/%.dep)

DEPPROG := _build/tools/dependencies
LIB := _build/lib/libpcg_random.a _build/lib/handymacros.o
CWARNINGS := -Wall -Wwrite-strings -Wcast-qual -Wno-format-truncation -Wno-format-overflow -Wno-maybe-uninitialized -Wno-alloc-size-larger-than -Wno-unused-local-typedefs
CFLAGS := -std=gnu11 $(CWARNINGS) `$(DEPPROG) --cflags` -I src -I lib/pcg-random/include -I lib/handymacros
DEPFLAGS = -MT '$$(OBJDIR)/$(1).o' -MMD -MP -MF '_build/obj/deps/$(1).dep'
LDLIBS := -L _build/lib -lpcg_random _build/lib/handymacros.o -lm `$(DEPPROG) --libs`

ifeq (,$(filter debug test,$(MAKECMDGOALS)))
	OBJDIR := _build/obj/release
	CPPFLAGS += -D NDEBUG
	CFLAGS += -O2
else
	BINDIR := _build/debug
	OBJDIR := _build/obj/debug
	CFLAGS += -Og -g
endif
OBJ := $(SRC:src/%.c=$(OBJDIR)/%.o)
CLIH_OBJ := $(CLIH_SRC:src/%.c=$(OBJDIR)/%.o)

TESTSRC := $(wildcard test/*/*.c)
TESTSUBDIRS := $(shell cd test/ && find * -type d)
TESTCOMMONSRC := $(wildcard test/*.c)
TESTDEPFILES := $(TESTCOMMONSRC:test/%.c=_build/test/%.dep)
TESTOBJ := $(TESTCOMMONSRC:test/%.c=_build/test/%.o)
TESTEXE := $(TESTSRC:test/%.c=_build/test/%)
TESTDEPFLAGS = -MT '_build/test/$(1).o' -MMD -MP -MF '_build/test/$(1).dep'

CHROME=chromium

pkgname := gengraph
# GNU standard variables
prefix := /usr/local
bindir := $(prefix)/bin
datarootdir := $(prefix)/share
datadir := $(datarootdir)
docdir := $(datarootdir)/doc/$(pkgname)/
# Other stuff
binpath := $(bindir)/$(pkgname)
ourdatadir := $(datadir)/$(pkgname)/
completion := $(if $(portable_install),,bash)
pathToRoot := $(prefix)

shEsc = $(1)='$(subst ','\'',$($(1)))'

.PHONY: all release debug bin doc doc-html doc-pdf clean test merge split split-all split-debug install uninstall

.SILENT:

all: release doc-html _build/tools/clih/bash-completion

release debug: bin
bin: $(BINDIR)/gengraph $(MANUAL:%=$(BINDIR)/%)

doc: doc-html doc-pdf
doc-html: _build/gengraph.html
doc-pdf: _build/gengraph.pdf

clean:
	echo 'Removing directory _build/...'
	$(RM) -r _build

test: $(TESTEXE)

merge: gengraph.c
gengraph.c: $(SRC) $(shell find src/ -name '*.h') $(MANUAL)
	./gengraph merge

split: _build/tools/gengraph_c-split
	./$<
split-all: _build/tools/gengraph_c-compile split
	./$< $(MAKE) -$(MAKEFLAGS) CC='$(CC) -fdiagnostics-color'
split-debug: _build/tools/gengraph_c-compile split
	./$< $(MAKE) -$(MAKEFLAGS) debug CC='$(CC) -fdiagnostics-color'

$(BINDIR)/gengraph: $(OBJ) $(DEPPROG) $(LIB) | $(BINDIR)/
	echo 'Linking... Command is: $(LINK.o) $(OBJDIR)/**.o $(LDLIBS) -o $@'
	$(LINK.o) $(OBJ) $(LDLIBS) -o $@

_build/lib/libpcg_random.a: | _build/lib/
	echo "Compiling $@..."
	cd lib/pcg-random/src; $(MAKE) -$(MAKEFLAGS); cd ../../..
	mv lib/pcg-random/src/libpcg_random.a _build/lib/
_build/lib/handymacros.o: lib/handymacros/handymacros.c lib/handymacros/handymacros.h | _build/lib
	echo "Compiling HandyMacros..."
	$(COMPILE.c) $< -o $@

$(BINDIR)/%.txt: %.txt | $(BINDIR)/
	echo 'Copying $<...'
	cp -f $< $@

_build/gengraph.html: _build/tools/clih/generate-html-manual tools/clih/manual-template.html $(MANUAL) | _build/
	echo 'Generating $@...'
	./$^ > $@

_build/gengraph_base.pdf: _build/gengraph.html
	echo 'Generating $@ from $<...'
	$(CHROME) --headless --disable-gpu --no-pdf-header-footer --print-to-pdf=$@ $< 2> /dev/null || \
		echo '>> Failed. Is Chromium installed?'
_build/gengraph.pdf: _build/gengraph_base.pdf
	echo 'Compressing $< into $@...'
	title=`head -1 MANUAL.txt` && title=$${title%% [–(]*}
	gs -q -sDEVICE=pdfwrite -dNOPAUSE -dBATCH -sOutputFile=$@ -c "[ /Title ($$title) /DOCINFO pdfmark" -f $<

$(DEPPROG): CFLAGS := -std=gnu11 -O2 -Wall
$(DEPPROG): LDLIBS :=
_build/tools/gengraph_c-%: $(DEPPROG) $(LIB)
_build/tools/clih/%: tools/clih/%.c $(CLIH_OBJ) $(DEPPROG) $(LIB) | _build/tools/clih/
	echo 'Compiling $@... Command is: $(LINK.c) $< $(CLIH_OBJ) $(LDLIBS) -o $@'
	$(LINK.c) $< $(CLIH_OBJ) $(LDLIBS) -o $@
_build/tools/%: tools/%.c | _build/tools/
	echo 'Compiling $@... Command is: $(LINK.c) $< $(LDLIBS) -o $@'
	$(LINK.c) $< $(LDLIBS) -o $@

_build/test/%: test/%.c $(TESTOBJ) $(OBJ) $(LIB) | _build/test/
	echo 'Compiling $<...'
	$(LINK.c) $< $(TESTOBJ) $(filter-out $(OBJDIR)/gengraph-cli/main.o,$(OBJ)) $(LDLIBS) -o $@
	$@

$(BINDIR)/ _build/lib/ _build/tools/ _build/tools/clih/ $(OBJDIR)/ _build/obj/deps/ \
		$(SRCSUBDIRS:%=$(OBJDIR)/%/) $(SRCSUBDIRS:%=_build/obj/deps/%/) \
		_build/test/ $(TESTSUBDIRS:%=_build/test/%/):
	echo 'Creating directory $@...'
	mkdir -p $@

include $(wildcard $(DEPFILES) $(TESTDEPFILES))

.SECONDEXPANSION:

$(OBJDIR)/obj-start: | $(OBJDIR)/
	mkdir -p $(SRCSUBDIRS:%=$(OBJDIR)/%/) $(SRCSUBDIRS:%=_build/obj/deps/%/)
	echo 'Compilation command is: $(COMPILE.c) -o $(OBJDIR)/**.o '$(call DEPFLAGS,**)' $(OBJDIR)/**.o'
	touch $@
.INTERMEDIATE: $(OBJDIR)/obj-start

$(OBJDIR)/%.o: src/%.c $(DEPPROG) | $(OBJDIR)/obj-start
	echo 'Compiling $<...'
	$(COMPILE.c) $(OUTPUT_OPTION) $(call DEPFLAGS,$*) $<

_build/test/test-start: | _build/test/
	mkdir -p $(TESTSUBDIRS:%=_build/test/%/)
	touch $@
.INTERMEDIATE: _build/test/test-start

_build/test/%.o: test/%.c $(DEPPROG) | _build/test/test-start
	echo 'Compiling $<...' $(call TESTDEPFLAGS,$*)
	$(COMPILE.c) $(OUTPUT_OPTION) $(call TESTDEPFLAGS,$*) $<

.ONESHELL:

install: all
	confirm() {
		printf %s "$$1 [y/N] "
		read answer
		echo
		[ "$$answer" = y -o "$$answer" = Y -o "$$answer" = o -o "$$answer" = O ]
	}
	cEsc() {
		printf %s "$$1" | sed -e 's/\\/\\\\/g' -e 's/"/\\"/g'
	}
	$(call shEsc,binpath) $(call shEsc,datarootdir) $(call shEsc,ourdatadir) $(call shEsc,docdir)
	$(call shEsc,DESTDIR) $(call shEsc,pathToRoot)
	echo
	if [ ! "$(if $(portable_install),y,)" -a "`printf '%.1s%.1s%.1s' "$$binpath" "$$ourdatadir" "$$docdir"`" != /// ]; then
		if [ "$$DESTDIR" ]; then
			echo "Error: DESTDIR is specified and portable_install is not,"
			echo "but not all installation paths are absolute."
			exit 1
		else
			echo "Some of your installation paths seem not to be absolute."
			if confirm "Do you want them to be made absolute?"; then
				[ "`printf '%.1s' "$$binpath"`" = / ] || binpath="$$PWD/$$binpath"
				[ "`printf '%.1s' "$$ourdatadir"`" = / ] || ourdatadir="$$PWD/$$ourdatadir"
				[ "`printf '%.1s' "$$docdir"`" = / ] || docdir="$$PWD/$$docdir"
			fi
		fi
	fi
	docFiles="_build/gengraph.html README.md LICENSE.md `echo README.*.md LICENSE.*.md`"
	echo "Installation configuration:"
	[ "$$DESTDIR" ] && echo "   Actual root: $$DESTDIR" && DESTDIR="$$DESTDIR"/
	echo "   _build/gengraph --> $$binpath"
	echo "   Data ($(MANUAL)) --> $$ourdatadir"
	echo "   Documentation (_build/gengraph.html README.*.md LICENSE.*.md) --> $$docdir"
	echo "   Completion: $(if $(filter bash,$(completion)),Bash ($$datarootdir/bash-completion),none)"
	echo "   Use relative paths from program (portable install): $(if $(portable_install),yes,no)"
	if confirm "Proceed?"; then
		echo "Linking the program with the configuration..."
		mkdir -p "`dirname "$$DESTDIR$$binpath"`" &&
			esc_pathToRoot=`cEsc "$$pathToRoot"` &&
			esc_binPath=`cEsc "$$binpath"` esc_dataPath=`cEsc "$$ourdatadir"` esc_docPath=`cEsc "$$docdir"` &&
			echo "#include <gengraph-cli/config.h>
				AppPaths APP_PATHS = { .toRoot = \"$$esc_pathToRoot\",
				.bin = \"$$esc_binPath\", .data = \"$$esc_dataPath\", .doc = \"$$esc_docPath\",
				.relative = $(if $(portable_install),true,false) };" |
				$(LINK.c) $(filter-out $(OBJDIR)/gengraph-cli/config.o,$(OBJ)) $(LDLIBS) -x c - -o "$$DESTDIR$$binpath"
		chmod 755 "$$DESTDIR$$binpath"
		echo "Creating directories and copying files..."
		mkdir -p "$$DESTDIR$$ourdatadir" &&
			cp $(MANUAL) "$$DESTDIR$$ourdatadir"
		mkdir -p "$$DESTDIR$$docdir" &&
			cp $$docFiles "$$DESTDIR$$docdir"
		if [ "$(if $(filter bash,$(completion)),yes)" ]; then
			folder="$$DESTDIR$$datarootdir/bash-completion"
			mkdir -p "$$folder/completions" "$$folder/helpers"
			cp _build/tools/clih/bash-completion "$$folder/helpers/gengraph"
			cp tools/clih/bash-completion.sh "$$folder/completions/gengraph"
			echo >> "$$folder/completions/gengraph" "_GENGRAPH_COMPLETE_HELPER='$$datarootdir/bash-completion/helpers/gengraph'"
			echo >> "$$folder/completions/gengraph" "_GENGRAPH_MANUAL='$$ourdatadir/MANUAL.txt'"
		fi
		echo "Done."
	else
		echo "Please set the directories you want with a command such as one of these:"
		echo "   $(MAKE) install prefix=~/.local"
		echo "   $(MAKE) install DESTDIR=gengraph_portable portable_install=yes \\"
		echo "      prefix=. pathToRoot=.. completion=bash"
		echo "   $(MAKE) install DESTDIR=gengraph_portable portable_install=yes \\"
		echo "      binpath=gengraph ourdatadir=. docdir=. pathToRoot=."
		echo "   $(MAKE) install DESTDIR=some_other_root completion="
		echo "   $(MAKE) install -e"
	fi
	echo

uninstall:
	$(call shEsc,binpath) $(call shEsc,datarootdir) $(call shEsc,ourdatadir) $(call shEsc,docdir)
	$(call shEsc,DESTDIR)
	echo
	echo "Uninstallation configuration:"
	[ "$$DESTDIR" ] && echo "   Actual root: $$DESTDIR" && DESTDIR="$$DESTDIR"/
	echo "   Remove $$binpath"
	echo "   Remove directory $$ourdatadir"
	echo "   Remove directory $$docdir"
	$(if $(filter bash,$(completion)),,false &&) echo "   Remove $$datarootdir/bash-completion/{completions,helpers}/gengraph"
	printf %s "Proceed [y/N]? "
	read answer
	echo
	if [ "$$answer" = y -o "$$answer" = Y -o "$$answer" = o -o "$$answer" = O ]; then
		$(RM) "$$DESTDIR$$binpath"
		$(RM) -r "$$DESTDIR$$ourdatadir"
		$(RM) -r "$$DESTDIR$$docdir"
		bashComp="$$DESTDIR$$datarootdir/bash-completion"
		$(if $(filter bash,$(completion)),,false &&)
			$(RM) "$$bashComp/completions/gengraph" "$$bashComp/helpers/gengraph" &&
			(rmdir "$$bashComp/completions" "$$bashComp/helpers" "$$bashComp" 2> /dev/null)
		echo "Done."
	else
		echo "Please set the directories you want with a command such as:"
		echo "   $(MAKE) uninstall prefix=~/.local"
		echo "   $(MAKE) uninstall -e"
	fi
	echo
