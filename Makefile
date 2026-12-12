include $(wildcard Makefile.local)

AR := ar
CHROME := chromium

BUILD := _build
BINDIR := $(BUILD)
SRC := $(shell find src -name '*.c' | sort)
SRCSUBDIRS := $(shell cd src/ && find * -type d)
MANUAL := MANUAL.txt CHANGELOG.txt
DEPFILES := $(SRC:src/%.c=$(BUILD)/obj/deps/%.dep)

DEPPROG := $(BUILD)/tools/dependencies
DEPTEST = `$(LINK.c) $< -o $@-$(1) -DTEST_$(1) 2> /dev/null || echo -DUSE_$(2)`
LIB := $(BUILD)/lib/libclihe.a $(BUILD)/lib/libpcg_random.a $(BUILD)/lib/handymacros.o
CVERSION ?= gnu11
CWARNINGS := -Wall -Wextra -Wwrite-strings -Wcast-qual \
	-Wno-maybe-uninitialized -Wno-unused-local-typedefs -Wno-missing-field-initializers
CFLAGS := -std=$(CVERSION) $(CWARNINGS) `$(DEPPROG) --cflags` -Isrc \
	-Ilib/clihe/include -Ilib/pcg-random/include -Ilib/handymacros -Ilib/cwxwidgets/include $(MORE_CFLAGS)
DEPFLAGS = -MT '$$(OBJDIR)/$(1).o' -MMD -MP -MF '$(BUILD)/obj/deps/$(1).dep'
LDLIBS := -L$(BUILD)/lib -lclihe -lpcg_random $(BUILD)/lib/handymacros.o -lm `$(DEPPROG) --libs`
MAKEFLAGS += --no-print-directory

ifeq (1,$(USE_READLINE))
	CFLAGS += -DUSE_READLINE
	LDLIBS += -lreadline
endif
ifeq (1,$(USE_WX))
	LIB += $(BUILD)/lib/libcwx.a
	CFLAGS += `wx-config --cflags` -DUSE_WX
	LDLIBS := -lcwx_console $(LDLIBS) -lwxsvg `wx-config --libs core,base,webview` -lstdc++
endif
ifeq (,$(filter debug test build-test html-coverage,$(MAKECMDGOALS)))
	OBJDIR := $(BUILD)/obj/release
	CFLAGS += -DNDEBUG -O2
else
	BINDIR := $(BUILD)/debug
	OBJDIR := $(BUILD)/obj/debug
	CFLAGS += -Og -g -fprofile-arcs -ftest-coverage
	LDLIBS += -lgcov
	ifeq ($(USE_ASAN),1)
		CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
		LDLIBS += -fsanitize=address,undefined
	endif
endif
OBJ := $(SRC:src/%.c=$(OBJDIR)/%.o)
OBJ_NO_MAIN := $(filter-out $(OBJDIR)/gengraph-cli/main.o,$(OBJ))

TESTSRC := $(wildcard test/$(if $(TESTSECTION),$(TESTSECTION),*)/*.c)
TESTSUBDIRS := $(shell cd test/ && find * -type d)
TESTCOMMONSRC := $(wildcard test/*.c)
TESTDEPFILES := $(TESTCOMMONSRC:test/%.c=$(BUILD)/test/%.dep)
TESTOBJ := $(TESTCOMMONSRC:test/%.c=$(BUILD)/test/%.o)
TESTEXE := $(TESTSRC:test/%.c=$(BUILD)/test/%)
TESTDEPFLAGS = -MT '$(BUILD)/test/$(1).o' -MMD -MP -MF '$(BUILD)/test/$(1).dep'

pkgname := gengraph
# GNU standard variables
prefix := /usr/local
bindir := $(prefix)/bin
datarootdir := $(prefix)/share
datadir := $(datarootdir)
docdir := $(datarootdir)/doc/$(pkgname)/
# Other stuff
binpath := $(bindir)/$(pkgname)
ourdatadir := $(datadir)/$(pkgname)/
completion := $(if $(portable_install),,bash)
pathToRoot := $(prefix)

shEsc = $(1)='$(subst ','\'',$($(1)))'

.PHONY: all release debug bin doc doc-html doc-pdf clean build-test test clean-test html-coverage \
		merge split split-all split-debug gui install uninstall

.SILENT:

all: release doc-html $(BUILD)/tools/clihe/bash-completion

release debug: bin
bin: $(BINDIR)/gengraph $(MANUAL:%=$(BINDIR)/%)

doc: doc-html doc-pdf
doc-html: $(BUILD)/gengraph.html
doc-pdf: $(BUILD)/gengraph.pdf

clean:
	echo 'Removing directory $(BUILD)/...'
	$(RM) -r $(BUILD)
	echo 'Cleaning Clihe...'
	cd lib/clihe; $(MAKE) -s$(MAKEFLAGS) clean; cd ../..
	echo 'Cleaning PCG Random...'
	cd lib/pcg-random/src; $(MAKE) -s$(MAKEFLAGS) clean; cd ../../..
	echo 'Cleaning cwxWidgets...'
	cd lib/cwxwidgets; $(MAKE) -s$(MAKEFLAGS) clean; cd ../..
	echo 'Removing testing and profiling logs...'
	$(RM) -r coverage.* *.json *.html .gitlab-ci-local *.xml vgcore.*

build-test: $(TESTEXE)
test: build-test
	./run-tests.sh $(TESTSECTION)
clean-test:
	$(RM) $(TESTEXE)
html-coverage: test
	gcovr --html-details coverage.html --exclude-directory $(BUILD)/test

merge: gengraph.c
gengraph.c: $(SRC) $(shell find src/ -name '*.h') $(MANUAL)
	./gengraph /merge

split: $(BUILD)/tools/gengraph_c-split
	./$<
split-all: $(BUILD)/tools/gengraph_c-compile split
	./$< $(MAKE) -$(MAKEFLAGS) CC='$(CC) -fdiagnostics-color'
split-debug: $(BUILD)/tools/gengraph_c-compile split
	./$< $(MAKE) -$(MAKEFLAGS) debug CC='$(CC) -fdiagnostics-color'

gui: tools/gui/compile_flags.txt $(BINDIR)/gengraph-gui

$(BINDIR)/gengraph: $(OBJ) $(DEPPROG) $(LIB) | $(BINDIR)/
	echo 'Linking... Command is: $(LINK.o) $(OBJDIR)/**.o $(LDLIBS) -o $@'
	$(LINK.o) $(OBJ) $(LDLIBS) -o $@

$(BUILD)/lib/libclihe.a: $(wildcard lib/clihe/*/*.[ch]) lib/clihe/Makefile $(wildcard lib/handymacros/handymacros.[ch]) | $(BUILD)/lib/
	echo "Compiling Clihe..."
	cd lib/clihe; $(MAKE) -s$(MAKEFLAGS) lib AR=$(AR) CVERSION=$(CVERSION) MORE_CFLAGS="-I../handymacros $(MORE_CFLAGS)"; cd ../..
	cp lib/clihe/_bin/libclihe.a $(BUILD)/lib/
$(BUILD)/lib/libpcg_random.a: | $(BUILD)/lib/
	echo "Compiling PCG Random..."
	cd lib/pcg-random/src; $(MAKE) -s$(MAKEFLAGS) AR=$(AR); cd ../../..
	cp lib/pcg-random/src/libpcg_random.a $(BUILD)/lib/
$(BUILD)/lib/handymacros.o: $(wildcard lib/handymacros/handymacros.[ch]) | $(BUILD)/lib/
	echo "Compiling HandyMacros..."
	$(CC) -c $< -o $@
$(BUILD)/lib/libcwx.a: $(wildcard lib/cwxwidgets/src/*.[ch]pp) $(wildcard lib/cwxwidgets/include/cwx/*.h) lib/cwxwidgets/Makefile \
		$(wildcard lib/handymacros/handymacros.[ch]) | $(BUILD)/lib/
	echo "Compiling cwxWidgets..."
	cd lib/cwxwidgets; $(MAKE) -s$(MAKEFLAGS) lib AR=$(AR) CVERSION=$(CVERSION) MORE_C_CXX_FLAGS="-I../handymacros $(MORE_CFLAGS)"; cd ../..
	cp lib/cwxwidgets/_bin/libcwx.a lib/cwxwidgets/_bin/libcwx_console.a $(BUILD)/lib/

$(BINDIR)/%.txt: %.txt | $(BINDIR)/
	echo 'Copying $<...'
	cp -f $< $@

$(BUILD)/gengraph.html: $(BUILD)/tools/clihe/generate-html-manual tools/clihe/manual-template.html $(MANUAL) | $(BUILD)/
	echo 'Generating $@...'
	./$^ > $@

$(BUILD)/gengraph_base.pdf: $(BUILD)/gengraph.html
	echo 'Generating $@ from $< with $(CHROME)...'
	"$(CHROME)" --headless --disable-gpu --no-pdf-header-footer --print-to-pdf=$@ $< 2> /dev/null || echo '>> Failed.'
$(BUILD)/gengraph.pdf: $(BUILD)/gengraph_base.pdf
	echo 'Compressing $< into $@ with gs...'
	title=`head -1 MANUAL.txt` && title=$${title%% [–(]*}
	gs -q -sDEVICE=pdfwrite -dNOPAUSE -dBATCH -sOutputFile=$@ -c "[ /Title ($$title) /DOCINFO pdfmark" -f $<

$(DEPPROG): CFLAGS := -std=$(CVERSION) -O2 -Wall
$(DEPPROG): tools/dependencies.c | $(BUILD)/tools/
	echo 'Compiling $@... Command is: $(LINK.c) $(call DEPTEST,ARC4RANDOM,LIBBSD) $< -o $@'
	$(LINK.c) $(call DEPTEST,ARC4RANDOM,LIBBSD) $< -o $@
$(BUILD)/tools/gengraph_c-%: $(DEPPROG) $(LIB)
$(BUILD)/tools/clihe/%: tools/clihe/%.c $(DEPPROG) $(LIB) | $(BUILD)/tools/clihe/
	echo 'Compiling $@... Command is: $(LINK.c) $< $(LDLIBS) -o $@'
	$(LINK.c) $< $(LDLIBS) -o $@
tools/gui/compile_flags.txt: Makefile
	echo $(subst -I,-I../../,$(CFLAGS)) `wx-config --cflags` | tr " " "\n" > $@
$(BINDIR)/gengraph-gui: LDLIBS := -lcwx $(filter-out -lcwx_console,$(LDLIBS))
$(BINDIR)/gengraph-gui: $(wildcard tools/gui/*.c) $(OBJ_NO_MAIN) $(LIB) | $(BUILD)/tools
	echo 'Compiling $@... Command is: $(LINK.c) $(wildcard tools/gui/*.c) $(OBJDIR)/**.o $(LDLIBS) -o $@'
	$(LINK.c) $(wildcard tools/gui/*.c) $(OBJ_NO_MAIN) $(LDLIBS) -o $@

$(BUILD)/test/%: test/%.c $(TESTOBJ) $(OBJ_NO_MAIN) $(LIB) | $(BUILD)/test/test-start
	echo 'Compiling $<...'
	$(LINK.c) $< $(TESTOBJ) $(OBJ_NO_MAIN) $(LDLIBS) -o $@

$(BINDIR)/ $(BUILD)/lib/ $(BUILD)/tools/ $(BUILD)/tools/clihe/ $(OBJDIR)/ $(BUILD)/obj/deps/ \
		$(SRCSUBDIRS:%=$(OBJDIR)/%/) $(SRCSUBDIRS:%=$(BUILD)/obj/deps/%/) \
		$(BUILD)/test/ $(TESTSUBDIRS:%=$(BUILD)/test/%/):
	echo 'Creating directory $@...'
	mkdir -p $@

include $(wildcard $(DEPFILES) $(TESTDEPFILES))

.SECONDEXPANSION:

$(OBJDIR)/obj-start: | $(OBJDIR)/
	mkdir -p $(SRCSUBDIRS:%=$(OBJDIR)/%/) $(SRCSUBDIRS:%=$(BUILD)/obj/deps/%/)
	echo 'Compilation command is: $(COMPILE.c) -o $(OBJDIR)/**.o '$(call DEPFLAGS,**)' src/**.c'
	touch $@
.INTERMEDIATE: $(OBJDIR)/obj-start

$(OBJDIR)/%.o: src/%.c $(DEPPROG) | $(OBJDIR)/obj-start
	echo 'Compiling $<...'
	$(COMPILE.c) $(OUTPUT_OPTION) $(call DEPFLAGS,$*) $<

$(BUILD)/test/test-start: | $(BUILD)/test/
	mkdir -p $(TESTSUBDIRS:%=$(BUILD)/test/%/)
	touch $@
.INTERMEDIATE: $(BUILD)/test/test-start

$(BUILD)/test/%.o: test/%.c $(DEPPROG) | $(BUILD)/test/test-start
	echo 'Compiling $<...'
	$(COMPILE.c) $(OUTPUT_OPTION) $(call TESTDEPFLAGS,$*) $<

install: all
	$(call shEsc,binpath) $(call shEsc,datarootdir) $(call shEsc,ourdatadir) $(call shEsc,docdir) \
	$(call shEsc,DESTDIR) $(call shEsc,pathToRoot) portable_install=$(if $(portable_install),y,) \
	bash_completion=$(if $(filter bash,$(completion)),y,) \
	BUILD="$(BUILD)" MANUAL="$(MANUAL)" MAKE="$(MAKE)" \
	COMPILE="$(LINK.c) $(filter-out $(OBJDIR)/gengraph-cli/config.o,$(OBJ)) $(LDLIBS) -x c - -o" \
	./gengraph /install

uninstall:
	$(call shEsc,binpath) $(call shEsc,datarootdir) $(call shEsc,ourdatadir) $(call shEsc,docdir) \
	$(call shEsc,DESTDIR) bash_completion=$(if $(filter bash,$(completion)),y,) \
	MAKE="$(MAKE)" RM="$(RM)" \
	./gengraph /uninstall
