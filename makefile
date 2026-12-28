#
# FILE            makefile
#
# AUTHOR          Ken Zangelin
#
# Copyright 2026 Seamware
# SPDX-License-Identifier: Apache-2.0
#
#
# corJson is JSON and nothing else: the parser that produces a corTree, and the
# renderers that consume one. The tree itself - the node, building, lookup,
# clone, sort - is corTree. Also builds the `corJson` tool (what corTest pipes
# every response through, as `corJson -sort`).
#
# Every library in this stack is a SIBLING repo - `-I..` and `../<name>/lib<name>.a`
# is the layout, and it is part of the build contract rather than a convenience.
#
LIB_SO        = libcorJson.so
LIB           = libcorJson.a
CC            = gcc
INCLUDE       = -I..
DFLAGS        =
#
# EXTRA_CFLAGS - the hook for a caller that needs to ADD flags to this build.
# Not DFLAGS: `make DFLAGS=...` REPLACES it, and a `DFLAGS +=` here would be
# ignored along with it, so a caller adding one flag would drop every default.
#
CFLAGS        = -std=c11 -O2 -Wall -Wextra -Werror -fPIC -fstack-protector-strong $(DFLAGS) $(INCLUDE) -MMD -MP $(EXTRA_CFLAGS)

LIB_SOURCES   = CorJsonStatus.c      \
                corJsonConfig.c      \
                corJsonCreate.c      \
                corJsonParse.c       \
                corJsonRender.c      \
                corJsonRenderSize.c  \
                corJsonReset.c       \
                corJsonSax.c         \
                corJsonVersion.c

BUILD        ?= debug

#
# Traces (COR_T, COR_LIB_T) are compiled in for a debug build only - see corLog.h / corLibLog.h.
#
ifeq ($(BUILD),debug)
CFLAGS       += -DCOR_T_ON
endif
OBJDIR        = obj/$(BUILD)
OBJECTS       = $(LIB_SOURCES:%.c=$(OBJDIR)/%.o)
DEPS          = $(OBJECTS:.o=.d) $(OBJDIR)/$(TOOL).d $(TEST_OBJECTS:.o=.d)

#
# The libraries this one and its tool link against, by path rather than by -L/-l:
# the sibling checkout is the source of truth, and a -l would happily find an
# older copy installed somewhere on the system.
#
LIBS          = ../corTree/libcorTree.a ../corAlloc/libcorAlloc.a ../corLog/libcorLog.a ../corBase/libcorBase.a -lpthread -lrt -lm

TOOL          = corJson

#
# corJsonTest - the unit tests: test/<source>Test.c, one per source file, and the runner every cor library uses for its
# own (../corBase/corUnitTest.c - in no archive). `make test` builds and runs them; they stay in obj/.
#
TEST          = $(OBJDIR)/corJsonTest
TEST_SOURCES  = $(wildcard test/*Test.c)
TEST_OBJECTS  = $(TEST_SOURCES:%.c=$(OBJDIR)/%.o) $(OBJDIR)/test/corUnitTest.o
TEST_DIRS     = ../corTree ../corAlloc ../corLog ../corBase
TEST_ARCHIVES = $(foreach d,$(TEST_DIRS),$(d)/lib$(notdir $(d)).a)
TEST_LIBS     = -lm -lpthread $(TEST_LDFLAGS)

#
# The mocks - test/mocks.h names the system's functions that a test can replace: the linker sends the calls to them
#
ifeq ($(shell uname -s),Linux)
TEST_SOURCES += test/mocks.c
MOCKS         = $(shell awk -F', *' '/^COR_MOCK/ { print $$2 }' test/mocks.h)
TEST_LIBS    += $(MOCKS:%=-Wl,--wrap=%)
endif

#
# The archive and the shared library are built PER FLAVOUR, in $(OBJDIR), and then STAGED to the repo
# root, where every consumer links them (../corJson/libcorJson.a). Unconditionally, on every build:
# built in place, a debug archive is newer than obj/release/*.o, so `make BUILD=release` after a debug
# build found nothing to do and left the other flavour's archive in place. A plain cp, not cp -p:
# the staged file gets a new mtime, so whatever links it relinks. Copied and renamed, so a process
# that has the .so mapped keeps the old file.
#
all: $(OBJDIR)/$(LIB) $(OBJDIR)/$(LIB_SO) $(OBJDIR)/$(TOOL)
	@cp -f $(OBJDIR)/$(LIB) $(LIB).tmp && mv -f $(LIB).tmp $(LIB)
	@cp -f $(OBJDIR)/$(LIB_SO) $(LIB_SO).tmp && mv -f $(LIB_SO).tmp $(LIB_SO)
	@cp -f $(OBJDIR)/$(TOOL) $(TOOL).tmp && mv -f $(TOOL).tmp $(TOOL)

#
# The staged files by name - `make libcorJson.a` stages the current flavour's archive.
#
$(LIB): $(OBJDIR)/$(LIB)
	@cp -f $< $@.tmp && mv -f $@.tmp $@

$(LIB_SO): $(OBJDIR)/$(LIB_SO)
	@cp -f $< $@.tmp && mv -f $@.tmp $@

#
# corJson - the command line tool: parse, validate, sort and re-render JSON. Per flavour like the
# library, staged with it.
#
$(OBJDIR)/$(TOOL): corJsonTool.c $(OBJDIR)/$(LIB) $(OBJDIR)/.flags
	$(CC) $(CFLAGS) -o $@ corJsonTool.c $(OBJDIR)/$(LIB) $(LIBS)

#
# $(OBJDIR)/.flags - rebuild when the COMPILE LINE changes
#
# A flag change is invisible to every timestamp: the sources are older than the
# objects and make sees nothing to do, so the build silently keeps objects
# compiled with the previous flags. This records them and makes the objects
# depend on the record. The compiler is part of the line: `make pgo` passes
# CC="gcc -fprofile-use=...".
#
$(OBJDIR)/.flags: FORCE
	@mkdir -p $(OBJDIR)
	@echo '$(CC) $(CFLAGS)' | cmp -s - $@ || echo '$(CC) $(CFLAGS)' > $@

$(OBJDIR)/%.o: %.c $(OBJDIR)/.flags
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

#
# Removed first: `ar r` replaces and adds but never removes, so an object that
# is no longer built stays in the archive forever, and the next link quietly
# uses code that is not in the tree any more.
#
$(OBJDIR)/$(LIB): $(OBJECTS)
	@rm -f $@
	ar rcs $@ $(OBJECTS)

$(OBJDIR)/$(LIB_SO): $(OBJECTS)
	$(CC) -shared -o $@ $(OBJECTS)

$(TEST): $(TEST_OBJECTS) $(OBJDIR)/$(LIB)
	$(CC) -o $@ $(TEST_OBJECTS) $(OBJDIR)/$(LIB) $(TEST_ARCHIVES) $(TEST_LIBS)

$(OBJDIR)/test/corUnitTest.o: ../corBase/corUnitTest.c $(OBJDIR)/.flags
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -D_GNU_SOURCE -c $< -o $@

#
# test            the unit tests; T="<text> ..." - only those with the text in their name: make test T=<text>
# test-san        under the address and undefined-behaviour sanitizers
# test-valgrind   under valgrind: an error or a leak fails the test it is in
# coverage        the lines each source file has, and how many of them the tests ran - in the library, or in the copy a
#                 test has when it #includes the source for its static functions
#
test: $(TEST)
	$(TEST) $(T)

test-san:
	$(MAKE) BUILD=san EXTRA_CFLAGS="$(EXTRA_CFLAGS) -DCOR_T_ON -g -U_FORTIFY_SOURCE -fsanitize=address,undefined -fno-sanitize-recover=undefined" \
	        TEST_LDFLAGS="-fsanitize=address,undefined" obj/san/corJsonTest
	obj/san/corJsonTest $(T)

test-valgrind: $(TEST)
	COR_TREE_HEAP=malloc valgrind -q --leak-check=full --errors-for-leak-kinds=definite,indirect --error-exitcode=9 $(TEST) $(T)

coverage:
	@rm -rf obj/cov/*.gcda obj/cov/test/*.gcda
	$(MAKE) BUILD=cov EXTRA_CFLAGS="$(EXTRA_CFLAGS) -DCOR_T_ON --coverage -O0" TEST_LDFLAGS=--coverage obj/cov/corJsonTest
	obj/cov/corJsonTest > obj/cov/test.log || { cat obj/cov/test.log; exit 1; }
	@for f in $(LIB_SOURCES); do                                                                                \
	   { gcov -n -o obj/cov $$f; gcov -n -o obj/cov/test/$$(basename $$f .c)Test.o test/$$(basename $$f .c)Test.c; } 2> /dev/null | \
	   grep -A1 "^File '\(.*/\)\?$$f'" | sed -n "s/^Lines executed:\([0-9.]*\)% of \([0-9]*\)/\1 \2 $$f/p" |  \
	   sort -n | tail -1;                                                                                       \
	 done | sort -n | awk '{ hit += $$1 * $$2 / 100; all += $$2; printf "%6.1f %%  %4d  %s\n", $$1, $$2, $$3 }    \
	                       END { printf "%6.1f %%  %4d  all\n", 100 * hit / all, all }'

#
# arm64-test - the unit tests built for aarch64 and run under QEMU (packages gcc-aarch64-linux-gnu and
# qemu-user). Objects AND archives under obj/arm64 - the test target alone, so nothing is staged: the
# top-level library is what every sibling links, and an aarch64 one there breaks the next x86 build of
# all of them.
#
ARM64_CC      = aarch64-linux-gnu-gcc

arm64-test:
	for d in $(TEST_DIRS); do $(MAKE) -C $$d BUILD=arm64 CC=$(ARM64_CC) obj/arm64/lib$$(basename $$d).a || exit 1; done
	$(MAKE) BUILD=arm64 CC=$(ARM64_CC) TEST_ARCHIVES="$(foreach d,$(TEST_DIRS),$(d)/obj/arm64/lib$(notdir $(d)).a)" obj/arm64/corJsonTest
	qemu-aarch64 -L /usr/aarch64-linux-gnu obj/arm64/corJsonTest

#
# install - NOT a copy into /usr/local. Consumers compile with `-I..` and link
# `../corJson/libcorJson.a` straight out of the checkout; what is left is the
# sibling convention - the tool goes into bin/, where corLibs picks it up.
#
install: all
	@if [ ! -d bin ]; then mkdir bin; fi
	cp $(TOOL) bin/

di: all install

ci: clean install

clean:
	rm -rf obj $(LIB) $(LIB_SO) $(LIB).tmp $(LIB_SO).tmp $(TOOL) $(TOOL).tmp *.o *.d *.gcno *.gcda

FORCE:

.PHONY: arm64-test test test-san test-valgrind coverage all install di ci clean FORCE

-include $(DEPS)
