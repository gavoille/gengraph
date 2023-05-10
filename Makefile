SRC = $(wildcard src/*.c)
OBJ = $(SRC:src/%.c=_build/obj/%.o)
DEPFILES := $(SRC:src/%.c=_build/obj/deps/%.dep)
MAKEFILE := $(lastword $(MAKEFILE_LIST))

CWARNINGS = -Wall -Wno-unknown-warning-option -Wno-format-truncation
CFLAGS = -std=gnu99 $(CWARNINGS) -D NDEBUG `pkg-config --cflags libbsd-overlay 2> /dev/null` $(DEPFLAGS)
DEPFLAGS = -MT $@ -MMD -MP -MF _build/obj/deps/$*.dep
LDLIBS = -lm `pkg-config --libs libbsd-overlay 2> /dev/null`

all: _build/gengraph _build/gengraph.html

clean:
	rm -rf _build

_build/gengraph: $(OBJ) $(MAKEFILE) | _build/MANUAL.txt
	$(LINK.o) $(OBJ) $(LOADLIBES) $(LDLIBS) -o $@

_build/obj/%.o: src/%.c $(MAKEFILE) | _build/obj/deps
	$(COMPILE.c) $(OUTPUT_OPTION) $<

_build/MANUAL.txt: | _build
	ln -sf ../MANUAL.txt $@

_build/gengraph.html: MANUAL.txt CHANGELOG.txt scripts/manual-html.awk $(MAKEFILE) | _build
	cd scripts && awk -f manual-html.awk /dev/null > ../$@

_build _build/obj _build/obj/deps:
	mkdir -p $@

$(DEPFILES):

include $(DEPFILES)
