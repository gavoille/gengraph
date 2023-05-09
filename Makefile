SRC = $(wildcard src/*.c)
OBJ = $(SRC:src/%.c=_build/obj/%.o)
DEPFILES := $(SRC:src/%.c=_build/obj/deps/%.dep)
DOCSRC = MANUAL.txt CHANGELOG.txt
MAKEFILE := $(lastword $(MAKEFILE_LIST))

CWARNINGS = -Wall -Wno-unknown-warning-option -Wno-format-truncation
CFLAGS = -std=gnu99 $(CWARNINGS) -D NDEBUG `pkg-config --cflags libbsd-overlay 2> /dev/null` $(DEPFLAGS)
DEPFLAGS = -MT $@ -MMD -MP -MF _build/obj/deps/$*.dep
LDLIBS = -lm `pkg-config --libs libbsd-overlay 2> /dev/null`

all: _build/gengraph

clean:
	rm -rf _build

_build/gengraph: $(OBJ) _build/MANUAL.txt $(MAKEFILE) | _build
	$(LINK.o) $(OBJ) $(LOADLIBES) $(LDLIBS) -o $@

_build/obj/%.o: src/%.c $(MAKEFILE) | _build/obj/deps
	$(COMPILE.c) $(OUTPUT_OPTION) $<

_build/MANUAL.txt:
	ln -sf ../MANUAL.txt $@

_build/gengraph.html: $(DOCSRC) $(MAKEFILE) | _build
	cat $(DOCSRC) | groff -K utf-8 -T html > $@

_build _build/obj _build/obj/deps:
	mkdir -p $@

$(DEPFILES):

include $(DEPFILES)
