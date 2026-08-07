AR := ar
RANLIB := ranlib

ifeq ($(OS),Windows_NT)
	BIN := _bin/libclih.dll
else
	BIN := _bin/libclih.so
endif
ARBIN := _bin/libclih.a
SRC := $(wildcard src/*.c)
OBJ := $(SRC:src/%.c=_obj/%.o)
DEPFILES := $(OBJ:_obj/%.o=_obj/deps/%.dep)
HEADERS := $(wildcard include/*.h)
SAMPLE := _sample/clih-sample _sample/bash-completion
SAMPLE_FILES := $(wildcard _sample/*.txt) _sample/manual-template.html _sample/bash-completion.sh

CFLAGS := -std=gnu11 -O2 -Wall -Wwrite-strings -Wcast-qual -Wno-format-overflow -I include $(MORE_CFLAGS)
DEPFLAGS = -MT $@ -MMD -MP -MF _obj/deps/$*.dep
SAMPLE_LDLIBS := -L _bin -lclih -lhandymacros

prefix := /usr/local
includedir := $(prefix)/include
libdir := $(prefix)/lib


.PHONY: all bin lib sample clean install uninstall

all: bin lib sample

bin: $(BIN)

lib: $(ARBIN)

sample: $(SAMPLE) $(SAMPLE_FILES)

clean:
	rm -rf _bin _obj _sample

$(BIN): $(OBJ) | _bin
	$(LINK.o) -o $@ $(OBJ) -shared
	chmod -x $@

$(ARBIN): $(OBJ) | _bin
	$(AR) rc $@ $(OBJ)
	$(RANLIB) $@

_bin _obj _obj/deps _sample:
	mkdir -p $@

_obj/%.o: src/%.c | _obj _obj/deps
	$(COMPILE.c) -o $@ $(DEPFLAGS) -fPIC $<

_sample/clih-sample: sample/clih-sample.c $(ARBIN) $(HEADERS) | _sample
	$(LINK.c) $< -o $@ $(SAMPLE_LDLIBS)
	cp sample/MANUAL.*.txt sample/CHANGELOG.*.txt sample/manual-template.html _sample/
_sample/bash-completion: sample/bash-completion.c $(ARBIN) $(HEADERS) | _sample
	$(LINK.c) $< -o $@ $(SAMPLE_LDLIBS)
	cp sample/bash-completion.sh _sample/

_sample/%.txt: sample/%.txt | _sample
	cp $< $@
_sample/manual-template.html: sample/manual-template.html | _sample
	cp $< $@
_sample/bash-completion.sh: sample/bash-completion.sh | _sample
	cp $< $@

$(DEPFILES):

include $(DEPFILES)

.ONESHELL:

install: $(BIN) $(HEADERS)
	mkdir -p $(DESTDIR)$(includedir) $(DESTDIR)$(libdir)
	cp -f $(HEADERS) $(DESTDIR)$(includedir)
	cp -f $(BIN) $(DESTDIR)$(libdir)

uninstall:
	$(RM) $(HEADERS:include/%.h=$(DESTDIR)$(includedir)/%.h)
	$(RM) $(BIN:_bin/%=$(DESTDIR)$(libdir)/%)
