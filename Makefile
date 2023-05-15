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

.PHONY: all release debug doc bin clean merge split

all: release doc

release debug: bin

doc: _build/gengraph.html

bin: $(BINDIR)/gengraph

clean:
	rm -rf _build

split: gengraph.c _build/tools/split-gengraph_c
	_build/tools/split-gengraph_c < $<

$(BINDIR)/gengraph: $(OBJ) $(BINDIR)/MANUAL.txt
	$(LINK.o) $(OBJ) $(LOADLIBES) $(LDLIBS) -o $@

$(OBJDIR)/%.o: src/%.c | $(OBJDIR) _build/obj/deps
	$(COMPILE.c) $(OUTPUT_OPTION) $<

$(BINDIR)/MANUAL.txt: MANUAL.txt | $(BINDIR)
	cp -f $< $@

_build/gengraph.html: MANUAL.txt CHANGELOG.txt tools/manual-html.awk tools/manual-template.html | _build
	cd tools && awk -f manual-html.awk /dev/null > ../$@

_build/tools/split-gengraph_c: tools/split-gengraph_c.c | _build/tools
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
