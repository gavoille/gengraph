AR := ar
RANLIB := ranlib

ifeq ($(OS),Windows_NT)
	BIN := _bin/libclih.dll
else
	BIN := _bin/libclih.so
endif
LIB := _bin/libclih.a
SRC := $(wildcard src/*.c)
OBJ := $(SRC:src/%.c=_obj/%.o)
DEPFILES := $(OBJ:_obj/%.o=_obj/deps/%.dep)
HEADERS := $(wildcard include/*.h)

CFLAGS = -std=gnu11 -O2 -Wall -Wwrite-strings -Wcast-qual -Wno-format-overflow -I include
DEPFLAGS = -MT $@ -MMD -MP -MF _obj/deps/$*.dep

prefix := /usr/local
includedir := $(prefix)/include
libdir := $(prefix)/lib


.PHONY: all clean install uninstall

all: $(BIN) $(LIB)

test: $(BIN) $(TESTEXE)

clean:
	rm -rf _bin _obj _test

$(BIN): $(OBJ) | _bin
	$(LINK.o) -o $@ $(OBJ) -shared
	chmod -x $@

$(LIB): $(OBJ) | _bin
	$(AR) rc $@ $(OBJ)
	$(RANLIB) $@

_bin _obj _obj/deps _test:
	mkdir -p $@

_obj/%.o: src/%.c | _obj _obj/deps
	$(COMPILE.c) -o $@ $(DEPFLAGS) -fPIC $<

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
