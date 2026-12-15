# GENRA TECHNO: a VCV Rack 2 plugin (slug GenraTechno). Build:
#   make RACK_DIR=/path/to/Rack-SDK dist
RACK_DIR ?= ../..

SOURCES += $(wildcard src/*.cpp)
SOURCES += $(wildcard src/tg/*.cpp)
# the link hub of the GENRA plugins (Follow): from the shared code (../shared/src, Umbau 2026), through src/shared.cpp
# the TECHNO look of the shared modules (shared/src/core/Palette.hpp)
FLAGS += -DGENRA_LOOK=0

# (14 Dec 2026: DRUM-X and its JIANT core moved to GENRA Extras, ../extras)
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
$(LINK_DIR)/include/ableton/Link.hpp:
	sh ../tools/fetch_link.sh
build/src/shared_LinkGlue.cpp.o: CXXFLAGS += $(LINK_FLAGS)
build/src/shared_LinkGlue.cpp.o: $(LINK_DIR)/include/ableton/Link.hpp

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += licenses

include $(RACK_DIR)/plugin.mk
