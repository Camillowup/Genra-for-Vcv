# GENRA Extras: a VCV Rack 2 plugin (slug GenraExtras), 14 Dec 2026. The modules that left GENRA CHOP and GENRA TECHNO
# so that the packages stay small (Bastian): KRATZ, SCHLEIFE, DRUM-X. In GENRA CHOP's look, with its dark mode.
# Build:  make RACK_DIR=/path/to/Rack-SDK dist
RACK_DIR ?= ../..

SOURCES += $(wildcard src/*.cpp)
SOURCES += $(wildcard src/kratz/*.cpp)
SOURCES += $(wildcard src/schleife/*.cpp)
SOURCES += $(wildcard src/kugel/*.cpp)
# the look of GENRA CHOP (shared/src/core/Palette.hpp): RETRO, with the dark mode (res/dark, core/Look.hpp)
FLAGS += -DGENRA_LOOK=1

# ---------------------------------------------------------------- the JIANT core of DRUM-X (as in GENRA Instruments)
# The engine of the JIANT FM firmware as its own small shared library (../jiantcore/drumcore.c); every DRUM-X loads a
# private copy (the firmware keeps its state in static variables). The sources come packed in ../jiant.tar.gz.
include $(RACK_DIR)/arch.mk
CORE_CC ?= $(CC)
CORE_FLAGS := -std=gnu11 -O2 -w -ffp-contract=off -DFELUCCA_VERSION='"VCV"' -I../jiant/build/gen -I../jiant/firmware/src
ifdef ARCH_LIN
	CORE_EXT := so
	CORE_FLAGS += -fPIC -fvisibility=hidden -shared
	CORE_LIBS := -lm
endif
ifdef ARCH_MAC
	CORE_EXT := dylib
	CORE_FLAGS += -fPIC -fvisibility=hidden -dynamiclib -include ../jiantcore/mac_section.h
	CORE_LIBS := -lm
endif
ifdef ARCH_WIN
	CORE_CC := gcc
	CORE_EXT := dll
	CORE_FLAGS += -shared -I../jiantcore/compat -static
	CORE_LIBS := -lm -lwinpthread
endif
CORES := res/drumcore.$(CORE_EXT)
JIANT_STAMP := ../jiant/.unpacked
$(JIANT_STAMP): ../jiant.tar.gz
	cd .. && tar xzf jiant.tar.gz
	touch $@
res/%core.$(CORE_EXT): ../jiantcore/%core.c ../jiantcore/%core.h $(JIANT_STAMP)
	@mkdir -p res
	$(CORE_CC) $(CORE_FLAGS) $(filter --target% -arch% -march% -mmacosx-version-min%,$(FLAGS)) -o $@ $< $(CORE_LIBS)
all: $(CORES)
dist: $(CORES)
# std::thread / std::mutex (KRATZ's loader, the link hub)
ifndef ARCH_WIN
	LDFLAGS += -lpthread
endif

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += licenses

include $(RACK_DIR)/plugin.mk

clean: clean-cores
clean-cores:
	rm -f res/*core.so res/*core.dylib res/*core.dll
