BINDIR = _build
SRC = $(wildcard src/*.c)
OBJ = $(SRC:src/%.c=$(OBJDIR)/%.o)
DEPFILES = $(SRC:src/%.c=_build/obj/deps/%.dep)

CWARNINGS = -Wall -Wno-unknown-warning-option -Wno-format-truncation -Wno-maybe-uninitialized
CFLAGS = -std=gnu99 $(CWARNINGS) `pkg-config --cflags libbsd-overlay 2> /dev/null` $(DEPFLAGS)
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

.PHONY: all release debug doc bin clean

all: release doc

release debug: bin

doc: _build/gengraph.html

bin: $(BINDIR)/gengraph

clean:
	rm -rf _build

$(BINDIR)/gengraph: $(OBJ) $(BINDIR)/MANUAL.txt
	$(LINK.o) $(OBJ) $(LOADLIBES) $(LDLIBS) -o $@

$(OBJDIR)/%.o: src/%.c | $(OBJDIR) _build/obj/deps
	$(COMPILE.c) $(OUTPUT_OPTION) $<

$(BINDIR)/MANUAL.txt: MANUAL.txt | $(BINDIR)
	cp -f $< $@

_build/gengraph.html: MANUAL.txt CHANGELOG.txt scripts/manual-html.awk scripts/manual-template.html | _build
	cd scripts && awk -f manual-html.awk /dev/null > ../$@

$(BINDIR) $(OBJDIR) _build/obj/deps:
	mkdir -p $@

$(DEPFILES):

include $(DEPFILES)
