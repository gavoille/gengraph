AR := ar

LIB1 := _bin/libcwx.a
LIB2 := _bin/libcwx_console.a
LIB := $(LIB1) $(LIB2)
ifeq ($(OS),Windows_NT)
	BIN1 := _bin/libcwx.dll
	BIN2 := _bin/libcwx_console.dll
	INSTALLED = $(LIB)
else
	BIN1 := _bin/libcwx.so
	BIN2 := _bin/libcwx_console.so
	INSTALLED = $(BIN)
endif
BIN := $(BIN1) $(BIN2)
SRC := $(wildcard src/*.c src/*.cpp)
OBJ := $(SRC:src/%=_obj/%.o)
DEPFILES := $(OBJ:_obj/%.o=_obj/deps/%.dep)
TESTFOLDERS := $(wildcard test/*)
TESTNAMES := $(TESTFOLDERS:test/%=%)
TESTEXE := $(TESTNAMES:%=_test/%)
HEADERS := $(wildcard include/cwx/*.h)

CVERSION = gnu11
CXXVERSION = gnu++11
CWARNINGS = -Wall -Wcast-qual -Wcast-function-type -Wno-array-bounds -Wno-unknown-warning-option
CXXWARNINGS = -Wno-cast-function-type-strict -Wno-mismatched-tags
C_CXX_FLAGS = -O2 $(CWARNINGS) -Iinclude $(MORE_C_CXX_FLAGS)
CFLAGS = -std=$(CVERSION) $(C_CXX_FLAGS) `wx-config --cflags`
CXXFLAGS = -std=$(CXXVERSION) $(C_CXX_FLAGS) $(CXXWARNINGS) `wx-config --cxxflags` -x c++
DEPFLAGS = -MT $@ -MMD -MP -MF _obj/deps/$*.$(1).dep
LDLIBS = -lwxsvg `wx-config --libs core,base,webview` -lhandymacros -lm

prefix := /usr/local
includedir := $(prefix)/include
libdir := $(prefix)/lib


.PHONY: all bin lib test run-test clean

all: compile_flags.txt bin lib

bin: $(BIN)
lib: $(LIB)

test: $(INSTALLED) $(TESTEXE)

clean:
	rm -rf _bin _obj _test

compile_flags.txt: Makefile
	echo $(C_CXX_FLAGS) `wx-config --cppflags` | tr " " "\n" > compile_flags.txt

$(BIN1): $(filter-out _obj/main_console.cpp.o,$(OBJ)) | _bin
	$(CXX) -o $@ $^ -shared $(LDLIBS)
	chmod -x $@
$(BIN2): $(filter-out _obj/main.cpp.o,$(OBJ)) | _bin
	$(CXX) -o $@ $^ -shared $(LDLIBS)
	chmod -x $@

$(LIB1): $(filter-out _obj/main_console.cpp.o,$(OBJ)) | _bin
	$(AR) rcs $@ $^
$(LIB2): $(filter-out _obj/main.cpp.o,$(OBJ)) | _bin
	$(AR) rcs $@ $^

_bin _obj _obj/deps _test:
	mkdir -p $@

_obj/%.c.o: src/%.c | _obj _obj/deps
	$(COMPILE.c) -o $@ $(call DEPFLAGS,c) -fPIC $<
_obj/%.cpp.o: src/%.cpp | _obj _obj/deps
	$(COMPILE.cpp) `wx-config --cxxflags` -o $@ $(call DEPFLAGS,cpp) -fPIC $<

_test/%: test/%/main.c $(BIN) | _test
	$(LINK.c) -o $@ $< -L_bin -lcwx $(LDLIBS) -lstdc++

$(DEPFILES):

include $(wildcard $(DEPFILES))

.ONESHELL:

run-test: $(if $(test),_$(wildcard test/$(test)-*),$(TESTEXE))
	@
	if [ "$(test)" ]; then
		cd "$(wildcard test/$(test)-*)"; ../../$(wildcard _test/$(test)-*); cd ../..
	else
		for test in $(TESTNAMES); do
			cd "test/$$test"; ../../_test/$$test; cd ../..
		done
	fi

install: $(INSTALLED) $(HEADERS)
	mkdir -p $(DESTDIR)$(includedir)/cwx $(DESTDIR)$(libdir)
	cp -f $(HEADERS) $(DESTDIR)$(includedir)/cwx
	cp -f $(INSTALLED) $(DESTDIR)$(libdir)

uninstall:
	$(RM) -r $(DESTDIR)$(includedir)/cwx
	$(RM) $(INSTALLED:_bin/%=$(DESTDIR)$(libdir)/%)
