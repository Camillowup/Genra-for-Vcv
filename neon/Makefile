# GENRA NEON PUNK (slug GenraNeon): the neon modules WELLE … FLUT and KEHLE (Umbau 2026: in Genra-for-Vcv, neon/; the
# shared parts from ../shared/src, the knobs in res/knob). Build: make RACK_DIR=/path/to/Rack-SDK dist
RACK_DIR ?= ../..

SOURCES += $(wildcard src/*.cpp) $(wildcard src/*/*.cpp)

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)

include $(RACK_DIR)/arch.mk

include $(RACK_DIR)/plugin.mk
