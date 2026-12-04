.DEFAULT_GOAL := all
TARGET = osu-psp-native
OBJS = src/main.o src/beatmap.o src/osu_rules.o src/psp_input.o src/psp_ui.o src/mode_input.o \
       src/mania_port.o src/taiko_port.o src/catch_port.o
INCDIR = src
CFLAGS = -O2 -G0 -Wall -Wextra -std=c99 -fno-strict-aliasing
CXXFLAGS = $(CFLAGS)
ASFLAGS = $(CFLAGS)
LIBS = -lpspgu -lpspdisplay -lpspge -lpspctrl -lm

.PHONY: host-test
host-test:
	./tests/run-host-tests.sh

ifneq ($(MAKECMDGOALS),host-test)
PSPDEV ?= $(HOME)/pspdev
PSP_CONFIG := $(PSPDEV)/bin/psp-config
ifeq ($(wildcard $(PSP_CONFIG)),)
$(error PSPDEV not found. Set PSPDEV=/path/to/pspdev)
endif
PSPSDK := $(shell $(PSP_CONFIG) --pspsdk-path)
export PATH := $(PSPDEV)/bin:$(PATH)

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = osu!lazer PSP Native Circle MVP + Ruleset Kernels
PSP_FW_VERSION = 660

include $(PSPSDK)/lib/build.mak
endif
