BINDIR = _build
SRC = $(wildcard src/*.c src/*/*.c)
OBJ = $(SRC:src/%.c=$(OBJDIR)/%.o)
DEPFILES = $(SRC:src/%.c=_build/obj/deps/%.dep)
MANUAL = MANUAL.txt CHANGELOG.txt

CWARNINGS = -Wall -Wno-unknown-warning-option -Wno-format-truncation -Wno-format-overflow -Wno-maybe-uninitialized
CFLAGS = -std=gnu99 $(CWARNINGS) `pkg-config --cflags libbsd-overlay 2> /dev/null`
DEPFLAGS = -MT $@ -MMD -MP -MF _build/obj/deps/$*.dep
LDLIBS = -lm `pkg-config --libs libbsd-overlay 2> /dev/null`

ifneq (debug,$(filter debug,$(MAKECMDGOALS)))
	OBJDIR = _build/obj/release
	CFLAGS += -D NDEBUG -O2
else
	BINDIR = _build/debug
	OBJDIR = _build/obj/debug
	CFLAGS += -Og -g
endif

INSTALL_PREFIX = /usr/local
INSTALL_BINPATH = $(INSTALL_PREFIX)/bin/gengraph
INSTALL_DATAPATH = $(INSTALL_PREFIX)/share/gengraph/
INSTALL_DOCPATH = $(INSTALL_PREFIX)/share/doc/gengraph/

.PHONY: all release debug doc bin run clean merge split install uninstall

all: release doc

release debug: bin

doc: _build/gengraph.html

bin: $(BINDIR)/gengraph

run: bin $(MANUAL:%=$(BINDIR)/%)
	cd $(BINDIR) && ./gengraph $(ARGS)

clean:
	rm -rf _build

split: _build/tools/split-gengraph_c
	./$<

$(BINDIR)/gengraph: $(OBJ)
	$(LINK.o) $(OBJ) $(LOADLIBES) $(LDLIBS) -o $@

$(OBJDIR)/%.o: src/%.c | $(OBJDIR) _build/obj/deps
	$(COMPILE.c) $(OUTPUT_OPTION) $(DEPFLAGS) $<

$(BINDIR)/%.txt: %.txt | $(BINDIR)
	cp -f $< $@

_build/gengraph.html: _build/tools/generate-html-manual tools/manual-template.html $(MANUAL) | _build
	./$^ > $@

_build/tools/generate-html-manual: CFLAGS += -iquote src
_build/tools/generate-html-manual: $(OBJDIR)/manual_parsing.o
_build/tools/%: tools/%.c | _build/tools
	$(LINK.c) $^ $(LOADLIBES) $(LDLIBS) -o $@

$(BINDIR) $(OBJDIR) _build/obj/deps _build/tools:
	mkdir -p $@

$(DEPFILES):

include $(DEPFILES)

.ONESHELL:

merge: src/*.h src/*.c $(MANUAL)
	@
	filename=gengraph.c
	rm -f "$$filename"
	echo "Merging src/*.h, src/*.c, src/*/*.h, src/*/*.c, $(MANUAL) into $$filename..."
	for file in src/*.h src/*.c src/*/*.h src/*/*.c; do
		echo "/////-- $$file"$$'\n' >> "$$filename"
		cat "$$file" >> "$$filename"
		echo $$'\n' >> "$$filename"
	done
	for file in $(MANUAL); do
		echo "/*****-- $$file"$$'\n' >> "$$filename"
		cat "$$file" >> "$$filename"
		echo $$'\n' >> "$$filename"
	done
	echo "--*****/" >> "$$filename"
	echo "Done."

install: all
	@
	function confirm {
		echo -n "$$1 [y/N] "
		read answer
		echo
		[ "$$answer" = y -o "$$answer" = Y -o "$$answer" = o -o "$$answer" = O ]
	}
	function escapeForC {
		str="$${1//\\/\\\\}"
		echo "$${str//\"/\\\"}"
	}
	INSTALL_BINPATH='$(INSTALL_BINPATH)' INSTALL_DATAPATH='$(INSTALL_DATAPATH)' INSTALL_DOCPATH='$(INSTALL_DOCPATH)'
	PWD=$(CURDIR)
	echo
	if [ "$${INSTALL_BINPATH:0:1}" != "/" -o "$${INSTALL_DATAPATH:0:1}" != "/" -o "$${INSTALL_DOCPATH:0:1}" != "/" ]; then
		echo "Some of your installation paths do not seem to be absolute."
		if confirm "Do you want them to be prepended with \$$PWD?"; then
			[ "$${INSTALL_BINPATH:0:1}" = "/" ] || INSTALL_BINPATH="$$PWD/$$INSTALL_BINPATH"
			[ "$${INSTALL_DATAPATH:0:1}" = "/" ] || INSTALL_DATAPATH="$$PWD/$$INSTALL_DATAPATH"
			[ "$${INSTALL_DOCPATH:0:1}" = "/" ] || INSTALL_DOCPATH="$$PWD/$$INSTALL_DOCPATH"
		fi
	fi
	echo "Installation configuration:"
	echo "  _build/gengraph --> $$INSTALL_BINPATH"
	echo "  Data ($(MANUAL)) --> $$INSTALL_DATAPATH"
	echo "  Documentation (gengraph.html) --> $$INSTALL_DOCPATH"
	if confirm "Proceed?"; then
		echo "Linking the program with the configuration..."
		ESC_BINPATH=`escapeForC "$$INSTALL_DATA_PATH"` ESC_DATAPATH=`escapeForC "$$INSTALL_DATAPATH"` ESC_DOCPATH=`escapeForC "$$INSTALL_DOCPATH"`
		mkdir -p "$$(dirname "$$INSTALL_BINPATH")" &&
		echo "char const * BINPATH = \"$$ESC_BINPATH\", * DATAPATH = \"$$ESC_DATAPATH\", * DOCPATH = \"$$ESC_DOCPATH\";" |
		$(LINK.c) $(filter-out $(OBJDIR)/stdpaths.o,$(OBJ)) -x c - $(LOADLIBES) $(LDLIBS) -o "$$INSTALL_BINPATH"
		echo "Creating directories and copying files..."
		mkdir -p "$$INSTALL_DATAPATH" &&
		cp $(MANUAL) "$$INSTALL_DATAPATH"
		mkdir -p "$$INSTALL_DOCPATH" &&
		cp _build/gengraph.html "$$INSTALL_DOCPATH/gengraph.html"
		echo "Done."
	else
		echo "Please set the directories you want with a command such as:"
		echo "  make install INSTALL_PREFIX=/usr"
		echo "or:"
		echo "  make install INSTALL_BINPATH=/usr/bin/gengraph INSTALL_DATAPATH=/usr/share/gengraph INSTALL_DOCPATH=/usr/share/doc/gengraph"
	fi
	echo

uninstall:
	@
	echo
	echo "Uninstallation configuration:"
	echo "  Remove $(INSTALL_BINPATH)"
	echo "  Remove directory $(INSTALL_DATAPATH)"
	echo "  Remove directory $(INSTALL_DOCPATH)"
	echo -n "Proceed [y/N]? "
	read confirm
	echo
	if [ "$$confirm" = y -o "$$confirm" = Y -o "$$confirm" = o -o "$$confirm" = O ]; then
		rm -f $(INSTALL_BINPATH)
		rm -rf $(INSTALL_DATAPATH)
		rm -rf $(INSTALL_DOCPATH)
		echo "Done."
	else
		echo "Please set the directories you want with a command such as:"
		echo "  make install INSTALL_PREFIX=/usr"
		echo "or:"
		echo "  make uninstall INSTALL_BINPATH=/usr/bin/gengraph INSTALL_DATAPATH=/usr/share/gengraph INSTALL_DOCPATH=/usr/share/doc/gengraph"
	fi
	echo
