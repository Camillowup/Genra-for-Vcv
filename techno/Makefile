# GENRA TECHNO: a VCV Rack 2 plugin (slug GenraTechno). Build:
#   make RACK_DIR=/path/to/Rack-SDK dist
RACK_DIR ?= ../..

SOURCES += $(wildcard src/*.cpp)
SOURCES += $(wildcard src/tg/*.cpp)
# the link hub of the GENRA plugins (Follow): from the shared code (../shared/src, Umbau 2026), through src/shared.cpp
# the TECHNO look of the shared modules (shared/src/core/Palette.hpp)
FLAGS += -DGENRA_LOOK=0

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)

include $(RACK_DIR)/plugin.mk
