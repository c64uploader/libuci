# 05_d64_mounter - Disk Image Explorer
# Modules: core codec ctrl dos siec
ifeq ($(origin CC),default)
CC       = cl65
endif
CC      ?= cl65
LIBUCI   = ../..
IS_OSCAR := $(findstring oscar,$(notdir $(CC)))
COMPILER_ID := $(if $(IS_OSCAR),oscar64,cc65)
BUILD    = build/$(COMPILER_ID)
SRCS     = main.c $(LIBUCI)/src/core.c $(LIBUCI)/src/codec.c $(LIBUCI)/src/ctrl.c $(LIBUCI)/src/dos.c $(LIBUCI)/src/siec.c
HEADERS  = $(wildcard $(LIBUCI)/include/*.h) $(LIBUCI)/src/internal.h
PRG      = $(BUILD)/05_d64_mounter.prg
C64U    ?= c64u

.PHONY: all run clean

all: $(PRG)

$(PRG): $(SRCS) $(HEADERS) | $(BUILD)
ifeq ($(IS_OSCAR),)
	$(CC) -t c64 -I$(LIBUCI)/include -O -o $@ $(SRCS)
else
	$(CC) -i=$(LIBUCI)/include -O3 -o=$@ $(SRCS)
endif

$(BUILD):
	mkdir -p $(BUILD)

run: $(PRG)
	curl -X POST --data-binary @$(PRG) "http://$(C64U)/v1/runners:run_prg"

clean:
	rm -rf build
