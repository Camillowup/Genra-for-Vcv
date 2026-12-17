# GENRA CHOP: a VCV Rack 2 plugin (slug GenraChop). Build:
#   make RACK_DIR=/path/to/Rack-SDK dist
# Self-contained: nothing to fetch (its own knobs, its own look; WARP's libraries are in dep/).
# 14 Dec 2026: KRATZ, SCHLEIFE and DRUM-X are in GENRA Extras (../extras); res/dark: the dark mode (tools/panels/dark.py).
RACK_DIR ?= ../..

SOURCES += $(wildcard src/*.cpp)
SOURCES += $(wildcard src/hh/*.cpp)
# the link hub of the GENRA plugins (Follow: the instruments can follow GENRA CHOP): from the shared code (../shared/src,
# Umbau 2026), compiled in through src/shared.cpp
# the RETRO look of the shared modules (shared/src/core/Palette.hpp, Umbau 2026)
FLAGS += -DGENRA_LOOK=1
# WARP: Rubber Band (GPL-2.0-or-later) and Signalsmith Stretch (MIT), both in dep/
SOURCES += $(wildcard src/warp/*.cpp)
FLAGS += -Idep -Idep/rubberband
# KISTE (16 Dec 2026: from GENRA Test): the crate digger, src/kiste. dr_libs (decoders) in dep/; its stems through
# demucs.cpp (dep/demucs, MIT), which needs C++17 and Eigen (header-only, MPL-2.0; MSYS2: mingw-w64-x86_64-eigen3)
SOURCES += $(wildcard src/kiste/*.cpp)
SOURCES += $(wildcard dep/demucs/*.cpp)
# MAP-PUSH (17 Dec 2026): the Ableton Push 2; its display through libusb (MSYS2: mingw-w64-x86_64-libusb), Windows for now
SOURCES += $(wildcard src/mappush/*.cpp)
EIGEN_DIR ?= /mingw64/include/eigen3

include $(RACK_DIR)/arch.mk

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
ifdef ARCH_WIN
LIBUSB_DIR ?= /mingw64
build/src/mappush/MapPush.cpp.o: CXXFLAGS += -DGENRA_PUSH_USB -I$(LIBUSB_DIR)/include/libusb-1.0
LDFLAGS += -Wl,-Bstatic -L$(LIBUSB_DIR)/lib -lusb-1.0 -Wl,-Bdynamic
endif
$(LINK_DIR)/include/ableton/Link.hpp:
	sh ../tools/fetch_link.sh
build/src/shared_LinkGlue.cpp.o: CXXFLAGS += $(LINK_FLAGS)
build/src/shared_LinkGlue.cpp.o: $(LINK_DIR)/include/ableton/Link.hpp

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += licenses

include $(RACK_DIR)/plugin.mk

# KISTE's stems: only these files see Eigen and C++17 (the rest stays C++11)
DEMUCS_FLAGS := -std=c++17 -I$(EIGEN_DIR) -Wno-unused-variable -Wno-sign-compare -Wno-unused-but-set-variable -Wno-deprecated-declarations
build/dep/demucs/%.cpp.o: CXXFLAGS += $(DEMUCS_FLAGS)
build/src/kiste/KisteStems.cpp.o: CXXFLAGS += $(DEMUCS_FLAGS)
