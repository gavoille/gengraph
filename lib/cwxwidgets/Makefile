AR := ar

ifeq ($(OS),Windows_NT)
	BIN := _bin/libcwx.dll
else
	BIN := _bin/libcwx.so
endif
LIB := _bin/libcwx.a
SRC := $(wildcard src/*.c src/*.cpp)
OBJ := $(SRC:src/%=_obj/%.o)
DEPFILES := $(OBJ:_obj/%.o=_obj/deps/%.dep)
TESTFOLDERS := $(wildcard test/*)
TESTNAMES := $(TESTFOLDERS:test/%=%)
TESTEXE := $(TESTNAMES:%=_test/%)
HEADERS := $(wildcard include/cwx/*.h)

CVERSION = c23
CXXVERSION = c++23
C_CXX_FLAGS = -O2 -Wpedantic -Wall -Wcast-qual -Wcast-function-type -Wno-array-bounds -Iinclude $(MORE_C_CXX_FLAGS)
CFLAGS = -std=$(CVERSION) $(C_CXX_FLAGS) `wx-config --cflags`
CXXFLAGS = -std=$(CXXVERSION) $(C_CXX_FLAGS) `wx-config --cxxflags` -x c++
DEPFLAGS = -MT $@ -MMD -MP -MF _obj/deps/$*.$(1).dep
LDLIBS = `wx-config --libs` -lhandymacros

prefix := /usr/local
includedir := $(prefix)/include
libdir := $(prefix)/lib


.PHONY: all bin lib test run-test clean

all: compile_flags.txt bin lib

bin: $(BIN)

lib: $(LIB)

test: bin $(TESTEXE)

clean:
	rm -rf _bin _obj _test

compile_flags.txt: Makefile
	echo $(C_CXX_FLAGS) `wx-config --cppflags` | tr " " "\n" > compile_flags.txt

$(BIN): $(OBJ) | _bin
	$(LINK.o) -o $@ $(OBJ) -shared
	chmod -x $@

$(LIB): $(OBJ) | _bin
	$(AR) rcs $@ $(OBJ)

_bin _obj _obj/deps _test:
	mkdir -p $@

_obj/%.c.o: src/%.c | _obj _obj/deps
	$(COMPILE.c) -o $@ $(call DEPFLAGS,c) -fPIC $<
_obj/%.cpp.o: src/%.cpp | _obj _obj/deps
	$(COMPILE.cpp) `wx-config --cxxflags` -o $@ $(call DEPFLAGS,cpp) -fPIC $<

_test/%: test/%/main.c $(BIN) | _test
	$(LINK.c) -o $@ $< -L_bin -lcwx $(LDLIBS)

$(DEPFILES):

include $(DEPFILES)

.ONESHELL:

run-test: $(if $(test),$(wildcard _test/$(test)-*),$(TESTEXE))
	@
	if [ "$(test)" ]; then
		cd "$(wildcard test/$(test)-*)"; ../../$(wildcard _test/$(test)-*)
	else
		for test in $(TESTNAMES); do
			cd "test/$$test"; ../../_test/$$test; cd ../..
		done
	fi

install: $(BIN) $(HEADERS)
	mkdir -p $(DESTDIR)$(includedir)/cwx $(DESTDIR)$(libdir)
	cp -f $(HEADERS) $(DESTDIR)$(includedir)/cwx
	cp -f $(BIN) $(DESTDIR)$(libdir)

uninstall:
	$(RM) -r $(DESTDIR)$(includedir)/cwx
	$(RM) $(BIN:_bin/%=$(DESTDIR)$(libdir)/%)
