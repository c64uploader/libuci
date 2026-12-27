# 02_http_client - HTTP Client
# Modules: core codec net
ifeq ($(origin CC),default)
CC       = cl65
endif
CC      ?= cl65
LIBUCI   = ../..
IS_OSCAR := $(findstring oscar,$(notdir $(CC)))
COMPILER_ID := $(if $(IS_OSCAR),oscar64,cc65)
BUILD    = build/$(COMPILER_ID)
SRCS     = main.c http_client.c json.c $(LIBUCI)/src/core.c $(LIBUCI)/src/codec.c $(LIBUCI)/src/net.c
HEADERS  = $(wildcard *.h) $(wildcard $(LIBUCI)/include/*.h) $(LIBUCI)/src/internal.h
PRG      = $(BUILD)/02_http_client.prg
LIBUCI_LIB = $(LIBUCI)/build/cc65/libuci.lib
C64U    ?= c64u

.PHONY: all run clean

all: $(PRG)

$(PRG): $(SRCS) $(HEADERS) $(if $(IS_OSCAR),,$(LIBUCI_LIB)) | $(BUILD)
ifeq ($(IS_OSCAR),)
	$(CC) -t c64 -I. -I$(LIBUCI)/include -O -o $@ $(filter-out $(LIBUCI)/src/%,$(SRCS)) $(LIBUCI_LIB)
else
	$(CC) -i=. -i=$(LIBUCI)/include -Os -o=$@ $(SRCS)
endif

$(LIBUCI_LIB): $(HEADERS) $(wildcard $(LIBUCI)/src/*.c)
	$(MAKE) -C $(LIBUCI) libuci-lib

$(BUILD):
	mkdir -p $(BUILD)

run: $(PRG)
	curl -X POST --data-binary @$(PRG) "http://$(C64U)/v1/runners:run_prg"

clean:
	rm -rf build
