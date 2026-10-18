AR := ar

LIB := _bin/libclihe.a
ifeq ($(OS),Windows_NT)
	BIN := _bin/libclihe.dll
	INSTALLED := $(LIB)
else
	BIN := _bin/libclihe.so
	INSTALLED := $(BIN)
endif
SRC := $(wildcard src/*.c)
OBJ := $(SRC:src/%.c=_obj/%.o)
DEPFILES := $(OBJ:_obj/%.o=_obj/deps/%.dep)
HEADERS := $(wildcard include/*.h)
SAMPLE := _sample/clihe-sample _sample/bash-completion
SAMPLE_FILES := $(wildcard _sample/*.txt) _sample/manual-template.html _sample/bash-completion.sh

CVERSION := gnu11
CFLAGS := -std=$(CVERSION) -O2 -Wall -Wwrite-strings -Wcast-qual -Wno-format-overflow -I include $(MORE_CFLAGS)
DEPFLAGS = -MT $@ -MMD -MP -MF _obj/deps/$*.dep
LD_LIBS := -lhandymacros
SAMPLE_LDLIBS := -L _bin -lclihe -lhandymacros

prefix := /usr/local
includedir := $(prefix)/include
libdir := $(prefix)/lib


.PHONY: all bin lib sample clean install uninstall

all: bin lib

bin: $(BIN)
lib: $(LIB)

sample: $(SAMPLE) $(SAMPLE_FILES)

clean:
	rm -rf _bin _obj _sample

$(BIN): $(OBJ) | _bin
	$(LINK.o) -o $@ $(OBJ) -shared $(LD_LIBS)
	chmod -x $@

$(LIB): $(OBJ) | _bin
	$(AR) rcs $@ $(OBJ)

_bin _obj _obj/deps _sample:
	mkdir -p $@

_obj/%.o: src/%.c | _obj _obj/deps
	$(COMPILE.c) -o $@ $(DEPFLAGS) -fPIC $<

_sample/clihe-sample: sample/clihe-sample.c $(LIB) $(HEADERS) | _sample
	$(LINK.c) $< -o $@ $(SAMPLE_LDLIBS)
	cp sample/MANUAL.*.txt sample/CHANGELOG.*.txt sample/manual-template.html _sample/
_sample/bash-completion: sample/bash-completion.c $(LIB) $(HEADERS) | _sample
	$(LINK.c) $< -o $@ $(SAMPLE_LDLIBS)
	cp sample/bash-completion.sh _sample/

_sample/%.txt: sample/%.txt | _sample
	cp $< $@
_sample/manual-template.html: sample/manual-template.html | _sample
	cp $< $@
_sample/bash-completion.sh: sample/bash-completion.sh | _sample
	cp $< $@

$(DEPFILES):

include $(wildcard $(DEPFILES))

.ONESHELL:

install: $(INSTALLED) $(HEADERS)
	mkdir -p $(DESTDIR)$(includedir) $(DESTDIR)$(libdir)
	cp -f $(HEADERS) $(DESTDIR)$(includedir)
	cp -f $(INSTALLED) $(DESTDIR)$(libdir)

uninstall:
	$(RM) $(HEADERS:include/%.h=$(DESTDIR)$(includedir)/%.h)
	$(RM) $(INSTALLED:_bin/%=$(DESTDIR)$(libdir)/%)
