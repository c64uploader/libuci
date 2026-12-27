# Makefile for libuci
#
# Builds example programs and hardware-in-the-loop tests for the
# Ultimate Command Interface.  Supports two compilers:
#
#   make               # cc65 (default, uses cl65)
#   make CC=oscar64    # oscar64
#
# Targets:
#   make              Build examples and tests
#   make examples     Build only the example programs
#   make build-tests  Build only the test PRGs
#   make test         Build test PRGs and run them on hardware (requires C64U_ADDRESS)
#   make clean        Remove all build artifacts
#   make help         Show available targets

# Configuration
ifeq ($(origin CC),default)
CC        = cl65
endif
CC       ?= cl65
AR = ar65
OSCAR64  ?= oscar64

# Test runner filter - pass a Go -run pattern to select tests,
# e.g.  make test TEST_RUN=TestDOS/SetTime
TEST_RUN ?=

# Detect compiler for flag differences.
IS_OSCAR := $(findstring oscar,$(notdir $(CC)))
COMPILER_ID := $(if $(IS_OSCAR),oscar64,cc65)
TEST_BUILD_DIR = tests/build/$(COMPILER_ID)

# Library sources
LIBSRCS  = src/core.c src/codec.c src/dos.c src/net.c src/ctrl.c src/siec.c
LIB_OBJS = $(patsubst src/%.c,tests/build/cc65/lib/%.o,$(LIBSRCS))
HEADERS  = $(wildcard include/*.h) src/internal.h
CC65_LIB = build/cc65/libuci.lib

# Example directories (each has its own Makefile)
EXAMPLE_DIRS := $(sort $(wildcard examples/*/))

# Test programs (one per source in tests/c/)
TEST_SRCS := $(wildcard tests/c/test_*.c)
TEST_PRGS := $(patsubst tests/c/%.c,$(TEST_BUILD_DIR)/%.prg,$(TEST_SRCS))
TEST_OBJS := $(patsubst tests/c/%.c,$(TEST_BUILD_DIR)/%.o,$(TEST_SRCS))

# Targets
.PHONY: all build-tests libuci-lib examples test size clean help

## all            Build examples and tests
all: examples build-tests

## examples       Build only the example programs
examples: $(if $(IS_OSCAR),,$(CC65_LIB))
	@set -e; for dir in $(EXAMPLE_DIRS); do $(MAKE) -C $$dir CC=$(CC); done

## libuci-lib     Build libuci.lib for cc65
libuci-lib: $(CC65_LIB)

## build-tests    Build only the test PRGs
build-tests: $(TEST_PRGS)

## test           Build and run tests on hardware (TEST_RUN=Pattern)
test: build-tests
ifeq ($(TEST_RUN),)
	CC="$(CC)" go -C tests/go test -v -timeout 10m
else
	CC="$(CC)" go -C tests/go test -v -timeout 10m -run '$(TEST_RUN)'
endif

SIZE_DIR = build/size
SIZE_PROGRAMS = init file
SIZE_PRGS = $(foreach p,$(SIZE_PROGRAMS), \
	$(SIZE_DIR)/cc65/$p-all.prg $(SIZE_DIR)/cc65/$p-lib.prg \
	$(SIZE_DIR)/oscar64/$p-O.prg $(SIZE_DIR)/oscar64/$p-Os.prg)

## size           Measure small programs with both compilers
size: $(SIZE_PRGS)
	@printf '%-32s %12s %12s %12s %12s\n' \
		'Program' 'cc65/all' 'cc65/lib' 'oscar64/-O' 'oscar64/-Os'
	@for name in $(SIZE_PROGRAMS); do \
		case $$name in \
			init) label='Only uci_init' ;; \
			file) label='Open, read and close a file' ;; \
		esac; \
		printf '%-32s %12s %12s %12s %12s\n' "$$label" \
			"`wc -c < $(SIZE_DIR)/cc65/$$name-all.prg`" \
			"`wc -c < $(SIZE_DIR)/cc65/$$name-lib.prg`" \
			"`wc -c < $(SIZE_DIR)/oscar64/$$name-O.prg`" \
			"`wc -c < $(SIZE_DIR)/oscar64/$$name-Os.prg`"; \
	done

## clean          Remove all build artifacts
clean:
	rm -rf build tests/build
	@for dir in $(EXAMPLE_DIRS); do $(MAKE) -C $$dir clean; done

## help           Show this help
help:
	@echo "Usage:  make <target> [VARIABLE=value]"
	@echo ""
	@grep -E '^## ' Makefile | \
	awk '{ sub(/^## /,""); split($$0, a, "  "); target=a[1]; desc=$$0; sub(/^[^ ]+  +/,"",desc); printf "  %-16s %s\n", target, desc }'

# Compile library sources once, shared by the cc65 library and make size
$(LIB_OBJS): tests/build/cc65/lib/%.o: src/%.c $(HEADERS)
	@mkdir -p $(dir $@)
	cl65 -t c64 -Iinclude -O -c -o $@ $<

$(CC65_LIB): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	@rm -f $@
	$(AR) a $@ $^

ifeq ($(IS_OSCAR),)
# Compile test sources to .o
$(TEST_OBJS): $(TEST_BUILD_DIR)/%.o: tests/c/%.c tests/c/harness.h $(HEADERS)
	@mkdir -p $(TEST_BUILD_DIR)
	$(CC) -t c64 -Iinclude -O -c -o $@ $<

# Link test programs
$(TEST_PRGS): $(TEST_BUILD_DIR)/%.prg: $(TEST_BUILD_DIR)/%.o $(CC65_LIB)
	$(CC) -t c64 -o $@ $^
else
# Compile test PRGs directly from sources with oscar64 (no -c option)
$(TEST_PRGS): $(TEST_BUILD_DIR)/%.prg: tests/c/%.c $(LIBSRCS) tests/c/harness.h $(HEADERS)
	@mkdir -p $(TEST_BUILD_DIR)
	$(CC) -i=include -O -o=$@ $< $(LIBSRCS)
endif

# Size report
$(SIZE_DIR)/cc65/%-all.prg: tools/size/%.c $(LIB_OBJS) $(HEADERS)
	@mkdir -p $(dir $@)
	cl65 -t c64 -Iinclude -O -c -o $(SIZE_DIR)/cc65/$*-all.o $<
	cl65 -t c64 -o $@ $(SIZE_DIR)/cc65/$*-all.o $(LIB_OBJS)

$(SIZE_DIR)/cc65/%-lib.prg: tools/size/%.c $(CC65_LIB)
	@mkdir -p $(dir $@)
	cl65 -t c64 -Iinclude -O -o $@ $< $(CC65_LIB)

$(SIZE_DIR)/oscar64/%-O.prg: tools/size/%.c $(LIBSRCS) $(HEADERS)
	@mkdir -p $(dir $@)
	$(OSCAR64) -i=include -O -o=$@ $< $(LIBSRCS)

$(SIZE_DIR)/oscar64/%-Os.prg: tools/size/%.c $(LIBSRCS) $(HEADERS)
	@mkdir -p $(dir $@)
	$(OSCAR64) -i=include -Os -o=$@ $< $(LIBSRCS)

## list-tests     Show available test names for TEST_RUN=
list-tests:
	@echo "Available tests (use with: make test TEST_RUN=<name>):"
	@echo ""
	@awk '/^func Test[A-Z]/ { sub(/^func /,""); sub(/\(.*/,""); suite=$$0 } \
	      /t\.Run\("/ { sub(/.*t\.Run\("/,""); sub(/".*/,""); print "  " suite "/" $$0 }' \
	      tests/go/suite_test.go | sort
