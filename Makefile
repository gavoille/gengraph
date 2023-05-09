SRC = $(wildcard src/*.c)
OBJ = $(SRC:src/%.c=_build/obj/%.o)
DOCSRC = MANUAL.txt CHANGELOG.txt
MAKEFILE := $(lastword $(MAKEFILE_LIST))

CFLAGS = -std=gnu99 -Wall -D NDEBUG `pkg-config --cflags libbsd-overlay 2> /dev/null`
LDLIBS = -lm `pkg-config --libs libbsd-overlay 2> /dev/null`

all: _build/gengraph

_build/gengraph: $(OBJ) _build/MANUAL.txt $(MAKEFILE) | _build
	$(LINK.o) $(OBJ) $(LOADLIBES) $(LDLIBS) -o $@

_build/obj/%.o: src/%.c $(MAKEFILE) | _build/obj
	$(COMPILE.c) $(OUTPUT_OPTION) $<

_build/MANUAL.txt:
	ln -sf ../MANUAL.txt $@

_build/gengraph.html: $(DOCSRC) $(MAKEFILE) | _build
	cat $(DOCSRC) | groff -K utf-8 -T html > $@

_build _build/obj:
	mkdir -p $@

clean:
	rm -rf _build
