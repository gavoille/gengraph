BINDIR = _build
SRC = $(wildcard src/*.c)
OBJ = $(SRC:src/%.c=$(OBJDIR)/%.o)
DEPFILES = $(SRC:src/%.c=_build/obj/deps/%.dep)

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

.PHONY: all release debug doc bin clean merge split install uninstall

all: release doc

release debug: bin

doc: _build/gengraph.html

bin: $(BINDIR)/gengraph

clean:
	rm -rf _build

split: _build/tools/split-gengraph_c
	./$<

$(BINDIR)/gengraph: $(OBJ) $(BINDIR)/MANUAL.txt
	$(LINK.o) $(OBJ) $(LOADLIBES) $(LDLIBS) -o $@

$(OBJDIR)/%.o: src/%.c | $(OBJDIR) _build/obj/deps
	$(COMPILE.c) $(OUTPUT_OPTION) $(DEPFLAGS) $<

$(BINDIR)/MANUAL.txt: MANUAL.txt | $(BINDIR)
	cp -f $< $@

_build/gengraph.html: _build/tools/generate-html-manual tools/manual-template.html MANUAL.txt CHANGELOG.txt | _build
	./$< tools/manual-template.html MANUAL.txt CHANGELOG.txt > $@

_build/tools/%: tools/%.c | _build/tools
	$(LINK.c) $^ $(LOADLIBES) $(LDLIBS) -o $@

$(BINDIR) $(OBJDIR) _build/obj/deps _build/tools:
	mkdir -p $@

$(DEPFILES):

include $(DEPFILES)

.ONESHELL:

merge: src/*.h src/*.c MANUAL.txt CHANGELOG.txt
	filename=gengraph.c
	rm -f "$$filename"
	for file in src/*.h src/*.c; do
		echo "/////-- $$file"$$'\n' >> "$$filename"
		cat "$$file" >> "$$filename"
		echo $$'\n' >> "$$filename"
	done
	for file in MANUAL.txt CHANGELOG.txt; do
		echo "/*****-- $$file"$$'\n' >> "$$filename"
		cat "$$file" >> "$$filename"
		echo $$'\n' >> "$$filename"
	done
	echo "--*****/" >> "$$filename"

install: all
	@
	INSTALL_BINPATH='$(INSTALL_BINPATH)' INSTALL_DATAPATH='$(INSTALL_DATAPATH)' INSTALL_DOCPATH='$(INSTALL_DOCPATH)'
	PWD=$(CURDIR)
	echo
	if [ "$${INSTALL_BINPATH:0:1}" != "/" -o "$${INSTALL_DATAPATH:0:1}" != "/" -o "$${INSTALL_DOCPATH:0:1}" != "/" ]; then
		echo "Some of your installation paths do not seem to be absolute."
		echo -n "Do you want them to be prepended with \$$PWD? [y/N] "
		read confirm
		if [ "$$confirm" = y -o "$$confirm" = Y -o "$$confirm" = o -o "$$confirm" = O ]; then
			[ "$${INSTALL_BINPATH:0:1}" = "/" ] || INSTALL_BINPATH="$$PWD/$$INSTALL_BINPATH"
			[ "$${INSTALL_DATAPATH:0:1}" = "/" ] || INSTALL_DATAPATH="$$PWD/$$INSTALL_DATAPATH"
			[ "$${INSTALL_DOCPATH:0:1}" = "/" ] || INSTALL_DOCPATH="$$PWD/$$INSTALL_DOCPATH"
		fi
		echo
	fi
	echo "Installation configuration:"
	echo "  _build/gengraph --> $$INSTALL_BINPATH"
	echo "  Data (MANUAL.txt) --> $$INSTALL_DATAPATH"
	echo "  Documentation (gengraph.html) --> $$INSTALL_DOCPATH"
	echo -n "Proceed [y/N]? "
	read confirm
	echo
	if [ "$$confirm" = y -o "$$confirm" = Y -o "$$confirm" = o -o "$$confirm" = O ]; then
		echo "Linking the program with the configuration..."
		mkdir -p $$(dirname "$$INSTALL_BINPATH")
		echo "char const * BINPATH = \"$$INSTALL_BINPATH\", * DATAPATH = \"$$INSTALL_DATAPATH\", * DOCPATH = \"$$INSTALL_DOCPATH\";" |
		$(LINK.c) $(filter-out $(OBJDIR)/stdpaths.o,$(OBJ)) -x c - $(LOADLIBES) $(LDLIBS) -o "$$INSTALL_BINPATH"
		echo "Creating directories and copying files..."
		mkdir -p "$$INSTALL_DATAPATH"
		cp -i MANUAL.txt "$$INSTALL_DATAPATH/MANUAL.txt"
		mkdir -p "$$INSTALL_DOCPATH"
		cp -i _build/gengraph.html "$$INSTALL_DOCPATH/gengraph.html"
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
	echo "  Remove $(INSTALL_DOCPATH)/gengraph.html"
	echo -n "Proceed [y/N]? "
	read confirm
	echo
	if [ "$$confirm" = y -o "$$confirm" = Y -o "$$confirm" = o -o "$$confirm" = O ]; then
		rm $(INSTALL_BINPATH)
		rm -r $(INSTALL_DATAPATH)
		rm $(INSTALL_DOCPATH)/gengraph.html
		echo "Done."
	else
		echo "Please set the directories you want with a command such as:"
		echo "  make install INSTALL_PREFIX=/usr"
		echo "or:"
		echo "  make uninstall INSTALL_BINPATH=/usr/bin/gengraph INSTALL_DATAPATH=/usr/share/gengraph INSTALL_DOCPATH=/usr/share/doc/gengraph"
	fi
	echo
