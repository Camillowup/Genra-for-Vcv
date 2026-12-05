# GENRA CHOP: a VCV Rack 2 plugin (slug GenraChop). Build:
#   make RACK_DIR=/path/to/Rack-SDK dist
# Self-contained: nothing to fetch (its own knobs, its own look; WARP's libraries are in dep/).
RACK_DIR ?= ../..

SOURCES += $(wildcard src/*.cpp)
SOURCES += $(wildcard src/hh/*.cpp)
# KRATZ and SCHLEIFE (from GENRA Test, Umbau 2026)
SOURCES += $(wildcard src/kratz/*.cpp)
SOURCES += $(wildcard src/schleife/*.cpp)
# the link hub of the GENRA plugins (Follow: the instruments can follow GENRA CHOP): from the shared code (../shared/src,
# Umbau 2026), compiled in through src/shared.cpp
# the RETRO look of the shared modules (shared/src/core/Palette.hpp, Umbau 2026)
FLAGS += -DGENRA_LOOK=1
# WARP: Rubber Band (GPL-2.0-or-later) and Signalsmith Stretch (MIT), both in dep/
SOURCES += $(wildcard src/warp/*.cpp)
FLAGS += -Idep -Idep/rubberband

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
# std::thread / std::mutex (SCHLAG's folder loader, the link hub)
ifndef ARCH_WIN
	LDFLAGS += -lpthread
endif

# ---------------------------------------------------------------- MAP-X's LINK section: Ableton Link (5 Dec 2026)
# Ableton Link (GPL-2.0-or-later) with asio (Boost licence), fetched by ../tools/fetch_link.sh into ../shared/dep/link
# (not in the repo). Only src/shared_LinkGlue.cpp sees its headers, with C++14 (the rest stays C++11).
LINK_DIR := ../shared/dep/link
LINK_FLAGS := -std=c++14 -w -I$(LINK_DIR)/include -I$(LINK_DIR)/modules/asio-standalone/asio/include
ifdef ARCH_LIN
	LINK_FLAGS += -DLINK_PLATFORM_LINUX=1
endif
ifdef ARCH_MAC
	LINK_FLAGS += -DLINK_PLATFORM_MACOSX=1
endif
ifdef ARCH_WIN
	LINK_FLAGS += -DLINK_PLATFORM_WINDOWS=1 -D_WIN32_WINNT=0x0601
	LDFLAGS += -lws2_32 -liphlpapi -lmswsock
endif
$(LINK_DIR)/include/ableton/Link.hpp:
	sh ../tools/fetch_link.sh
build/src/shared_LinkGlue.cpp.o: CXXFLAGS += $(LINK_FLAGS)
build/src/shared_LinkGlue.cpp.o: $(LINK_DIR)/include/ableton/Link.hpp

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += licenses

include $(RACK_DIR)/plugin.mk

clean: clean-cores
clean-cores:
	rm -f res/*core.so res/*core.dylib res/*core.dll
