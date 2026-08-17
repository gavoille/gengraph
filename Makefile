AR := ar

BUILD := _build
BINDIR := $(BUILD)
SRC := $(shell find src -name '*.c' | sort)
SRCSUBDIRS := $(shell cd src/ && find * -type d)
MANUAL := MANUAL.txt CHANGELOG.txt
DEPFILES := $(SRC:src/%.c=$(BUILD)/obj/deps/%.dep)

DEPPROG := $(BUILD)/tools/dependencies
LIB := $(BUILD)/lib/libclih.a $(BUILD)/lib/libpcg_random.a $(BUILD)/lib/handymacros.o
CVERSION := gnu11
CWARNINGS := -Wall -Wextra -Werror -Wwrite-strings -Wcast-qual \
	-Wno-maybe-uninitialized -Wno-unused-local-typedefs -Wno-missing-field-initializers
CFLAGS := -std=$(CVERSION) $(CWARNINGS) `$(DEPPROG) --cflags` -Isrc \
	-Ilib/clih/include -Ilib/pcg-random/include -Ilib/handymacros $(MORE_CFLAGS)
DEPFLAGS = -MT '$$(OBJDIR)/$(1).o' -MMD -MP -MF '$(BUILD)/obj/deps/$(1).dep'
LDLIBS := -L$(BUILD)/lib -lclih -lpcg_random $(BUILD)/lib/handymacros.o -lm `$(DEPPROG) --libs`
MAKEFLAGS += --no-print-directory

ifeq (,$(filter debug test build-test html-coverage,$(MAKECMDGOALS)))
	OBJDIR := $(BUILD)/obj/release
	CPPFLAGS += -D NDEBUG
	CFLAGS += -O2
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

TESTSRC := $(wildcard test/*/*.c)
TESTSUBDIRS := $(shell cd test/ && find * -type d)
TESTCOMMONSRC := $(wildcard test/*.c)
TESTDEPFILES := $(TESTCOMMONSRC:test/%.c=$(BUILD)/test/%.dep)
TESTOBJ := $(TESTCOMMONSRC:test/%.c=$(BUILD)/test/%.o)
TESTEXE := $(TESTSRC:test/%.c=$(BUILD)/test/%)
TESTDEPFLAGS = -MT '$(BUILD)/test/$(1).o' -MMD -MP -MF '$(BUILD)/test/$(1).dep'

CHROME=chromium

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

all: release doc-html $(BUILD)/tools/clih/bash-completion

release debug: bin
bin: $(BINDIR)/gengraph $(MANUAL:%=$(BINDIR)/%)

doc: doc-html doc-pdf
doc-html: $(BUILD)/gengraph.html
doc-pdf: $(BUILD)/gengraph.pdf

clean:
	echo 'Removing directory $(BUILD)/...'
	$(RM) -r $(BUILD)
	echo 'Cleaning Clih...'
	cd lib/clih; $(MAKE) -s$(MAKEFLAGS) clean; cd ../..
	echo 'Cleaning PCG Random...'
	cd lib/pcg-random/src; $(MAKE) -s$(MAKEFLAGS) clean; cd ../../..
	echo 'Removing testing and profiling logs...'
	$(RM) -r coverage.* *.json *.html .gitlab-ci-local *.xml

build-test: $(TESTEXE)
test: build-test
	./run-tests.sh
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

gui: tools/gui/compile_flags.txt $(BUILD)/tools/gui

$(BINDIR)/gengraph: $(OBJ) $(DEPPROG) $(LIB) | $(BINDIR)/
	echo 'Linking... Command is: $(LINK.o) $(OBJDIR)/**.o $(LDLIBS) -o $@'
	$(LINK.o) $(OBJ) $(LDLIBS) -o $@

$(BUILD)/lib/libclih.a: $(wildcard lib/clih/*/*.[ch]) lib/clih/Makefile | $(BUILD)/lib/
	echo "Compiling Clih..."
	cd lib/clih; $(MAKE) -s$(MAKEFLAGS) lib AR=$(AR) CVERSION=$(CVERSION) MORE_CFLAGS="-I../handymacros"; cd ../..
	cp lib/clih/_bin/libclih.a $(BUILD)/lib/
$(BUILD)/lib/libpcg_random.a: | $(BUILD)/lib/
	echo "Compiling PCG Random..."
	cd lib/pcg-random/src; $(MAKE) -s$(MAKEFLAGS) AR=$(AR); cd ../../..
	cp lib/pcg-random/src/libpcg_random.a $(BUILD)/lib/
$(BUILD)/lib/handymacros.o: lib/handymacros/handymacros.c lib/handymacros/handymacros.h | $(BUILD)/lib/
	echo "Compiling HandyMacros..."
	$(CC) -c $< -o $@
$(BUILD)/lib/libcwx.a: $(wildcard lib/cwxwidgets/src/*.cpp) $(wildcard lib/cwxwidgets/src/*.hpp) \
		$(wildcard lib/cwxwidgets/include/cwx/*.h) lib/cwxwidgets/Makefile | $(BUILD)/lib/
	echo "Compiling cwxWidgets..."
	cd lib/cwxwidgets; $(MAKE) -s$(MAKEFLAGS) lib AR=$(AR) CVERSION=$(CVERSION) MORE_C_CXX_FLAGS="-I../handymacros"; cd ../..
	cp lib/cwxwidgets/_bin/libcwx.a $(BUILD)/lib/

$(BINDIR)/%.txt: %.txt | $(BINDIR)/
	echo 'Copying $<...'
	cp -f $< $@

$(BUILD)/gengraph.html: $(BUILD)/tools/clih/generate-html-manual tools/clih/manual-template.html $(MANUAL) | $(BUILD)/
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
	echo 'Compiling $@... Command is: $(LINK.c) $< -o $@'
	$(LINK.c) $< -o $@
$(BUILD)/tools/gengraph_c-%: $(DEPPROG) $(LIB)
$(BUILD)/tools/clih/%: tools/clih/%.c $(DEPPROG) $(LIB) | $(BUILD)/tools/clih/
	echo 'Compiling $@... Command is: $(LINK.c) $< $(LDLIBS) -o $@'
	$(LINK.c) $< $(LDLIBS) -o $@
tools/gui/compile_flags.txt: Makefile
	echo $(subst -I,-I../../,$(CFLAGS)) `wx-config --cflags` | tr " " "\n" > $@
$(BUILD)/tools/gui: tools/gui/main.c $(OBJ_NO_MAIN) $(LIB) $(BUILD)/lib/libcwx.a | $(BUILD)/tools
	echo 'Compiling $@... Command is: $(LINK.c) -Ilib/cwxwidgets/include $< $(OBJDIR)/**.o -lcwx -lwxsvg $(LDLIBS) \
		`wx-config --cflags --libs` -lstdc++ -o $@'
	$(LINK.c) -Ilib/cwxwidgets/include $< $(OBJ_NO_MAIN) -lcwx -lwxsvg $(LDLIBS) `wx-config --cflags --libs` -lstdc++ -o $@

$(BUILD)/test/%: test/%.c $(TESTOBJ) $(OBJ_NO_MAIN) $(LIB) | $(BUILD)/test/test-start
	echo 'Compiling $<...'
	$(LINK.c) $< $(TESTOBJ) $(OBJ_NO_MAIN) $(LDLIBS) -o $@

$(BINDIR)/ $(BUILD)/lib/ $(BUILD)/tools/ $(BUILD)/tools/clih/ $(OBJDIR)/ $(BUILD)/obj/deps/ \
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

.ONESHELL:

install: all
	confirm() {
		printf %s "$$1 [y/N] "
		read answer
		echo
		[ "$$answer" = y -o "$$answer" = Y -o "$$answer" = o -o "$$answer" = O ]
	}
	cEsc() {
		printf %s "$$1" | sed -e 's/\\/\\\\/g' -e 's/"/\\"/g'
	}
	$(call shEsc,binpath) $(call shEsc,datarootdir) $(call shEsc,ourdatadir) $(call shEsc,docdir)
	$(call shEsc,DESTDIR) $(call shEsc,pathToRoot)
	echo
	if [ ! "$(if $(portable_install),y,)" -a "`printf '%.1s%.1s%.1s' "$$binpath" "$$ourdatadir" "$$docdir"`" != /// ]; then
		if [ "$$DESTDIR" ]; then
			echo "Error: DESTDIR is specified and portable_install is not,"
			echo "but not all installation paths are absolute."
			exit 1
		else
			echo "Some of your installation paths seem not to be absolute."
			if confirm "Do you want them to be made absolute?"; then
				[ "`printf '%.1s' "$$binpath"`" = / ] || binpath="$$PWD/$$binpath"
				[ "`printf '%.1s' "$$ourdatadir"`" = / ] || ourdatadir="$$PWD/$$ourdatadir"
				[ "`printf '%.1s' "$$docdir"`" = / ] || docdir="$$PWD/$$docdir"
			fi
		fi
	fi
	docFiles="$(BUILD)/gengraph.html README.md LICENSE.md `echo README.*.md LICENSE.*.md`"
	echo "Installation configuration:"
	[ "$$DESTDIR" ] && echo "   Actual root: $$DESTDIR" && DESTDIR="$$DESTDIR"/
	echo "   $(BUILD)/gengraph --> $$binpath"
	echo "   Data ($(MANUAL)) --> $$ourdatadir"
	echo "   Documentation ($(BUILD)/gengraph.html README.*.md LICENSE.*.md) --> $$docdir"
	echo "   Completion: $(if $(filter bash,$(completion)),Bash ($$datarootdir/bash-completion),none)"
	echo "   Use relative paths from program (portable install): $(if $(portable_install),yes,no)"
	if confirm "Proceed?"; then
		echo "Linking the program with the configuration..."
		mkdir -p "`dirname "$$DESTDIR$$binpath"`" &&
			esc_pathToRoot=`cEsc "$$pathToRoot"` &&
			esc_binPath=`cEsc "$$binpath"` esc_dataPath=`cEsc "$$ourdatadir"` esc_docPath=`cEsc "$$docdir"` &&
			echo "#include <gengraph-cli/config.h>
				AppPaths APP_PATHS = { .toRoot = \"$$esc_pathToRoot\",
				.bin = \"$$esc_binPath\", .data = \"$$esc_dataPath\", .doc = \"$$esc_docPath\",
				.relative = $(if $(portable_install),true,false) };" |
				$(LINK.c) $(filter-out $(OBJDIR)/gengraph-cli/config.o,$(OBJ)) $(LDLIBS) -x c - -o "$$DESTDIR$$binpath"
		chmod 755 "$$DESTDIR$$binpath"
		echo "Creating directories and copying files..."
		mkdir -p "$$DESTDIR$$ourdatadir" &&
			cp $(MANUAL) "$$DESTDIR$$ourdatadir"
		mkdir -p "$$DESTDIR$$docdir" &&
			cp $$docFiles "$$DESTDIR$$docdir"
		if [ "$(if $(filter bash,$(completion)),yes)" ]; then
			folder="$$DESTDIR$$datarootdir/bash-completion"
			mkdir -p "$$folder/completions" "$$folder/helpers"
			cp $(BUILD)/tools/clih/bash-completion "$$folder/helpers/gengraph"
			cp tools/clih/bash-completion.sh "$$folder/completions/gengraph"
			echo >> "$$folder/completions/gengraph" "_GENGRAPH_COMPLETE_HELPER='$$datarootdir/bash-completion/helpers/gengraph'"
			echo >> "$$folder/completions/gengraph" "_GENGRAPH_MANUAL='$$ourdatadir/MANUAL.txt'"
		fi
		echo "Done."
	else
		echo "Please set the directories you want with a command such as one of these:"
		echo "   $(MAKE) install prefix=~/.local"
		echo "   $(MAKE) install DESTDIR=gengraph_portable portable_install=yes \\"
		echo "      prefix=. pathToRoot=.. completion=bash"
		echo "   $(MAKE) install DESTDIR=gengraph_portable portable_install=yes \\"
		echo "      binpath=gengraph ourdatadir=. docdir=. pathToRoot=."
		echo "   $(MAKE) install DESTDIR=some_other_root completion="
		echo "   $(MAKE) install -e"
	fi
	echo

uninstall:
	$(call shEsc,binpath) $(call shEsc,datarootdir) $(call shEsc,ourdatadir) $(call shEsc,docdir)
	$(call shEsc,DESTDIR)
	echo
	echo "Uninstallation configuration:"
	[ "$$DESTDIR" ] && echo "   Actual root: $$DESTDIR" && DESTDIR="$$DESTDIR"/
	echo "   Remove $$binpath"
	echo "   Remove directory $$ourdatadir"
	echo "   Remove directory $$docdir"
	$(if $(filter bash,$(completion)),,false &&) echo "   Remove $$datarootdir/bash-completion/{completions,helpers}/gengraph"
	printf %s "Proceed [y/N]? "
	read answer
	echo
	if [ "$$answer" = y -o "$$answer" = Y -o "$$answer" = o -o "$$answer" = O ]; then
		$(RM) "$$DESTDIR$$binpath"
		$(RM) -r "$$DESTDIR$$ourdatadir"
		$(RM) -r "$$DESTDIR$$docdir"
		bashComp="$$DESTDIR$$datarootdir/bash-completion"
		$(if $(filter bash,$(completion)),,false &&)
			$(RM) "$$bashComp/completions/gengraph" "$$bashComp/helpers/gengraph" &&
			(rmdir "$$bashComp/completions" "$$bashComp/helpers" "$$bashComp" 2> /dev/null)
		echo "Done."
	else
		echo "Please set the directories you want with a command such as:"
		echo "   $(MAKE) uninstall prefix=~/.local"
		echo "   $(MAKE) uninstall -e"
	fi
	echo
	
