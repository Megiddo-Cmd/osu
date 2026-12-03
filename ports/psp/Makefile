TARGET = osu-psp
OBJS = src/main.o src/psp_ui.o src/psp_input.o src/mode_input.o src/beatmap.o src/audio_sync.o
INCDIR =
CFLAGS = -O2 -G0 -Wall -Wextra -std=c99
CXXFLAGS = $(CFLAGS)
ASFLAGS = $(CFLAGS)
LIBS = -lpspgu -lpspdisplay -lpspge -lpspctrl -lpspaudio -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = osu!lazer PSP Edition

PSPDEV ?= $(CURDIR)/.tools/pspdev
PSP_CONFIG := $(shell if test -x "$(PSPDEV)/bin/psp-config"; then echo "$(PSPDEV)/bin/psp-config"; else command -v psp-config 2>/dev/null; fi)
PSPSDK := $(shell $(PSP_CONFIG) --pspsdk-path 2>/dev/null)
ifeq ($(strip $(PSPSDK)),)
$(error PSPDEV not found. Run ./tools/setup-pspdev.sh or set PSPDEV=/path/to/pspdev)
endif
export PATH := $(PSPDEV)/bin:$(PATH)
include $(PSPSDK)/lib/build.mak
