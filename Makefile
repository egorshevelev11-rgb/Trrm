TARGET := NeonForge
BUILD := build
SOURCES := source
INCLUDES := include

CFLAGS := -O2 -Wall -Wextra -std=c++17 -D__SWITCH__ -DSDL_MAIN_HANDLED
CXXFLAGS := $(CFLAGS)
LDFLAGS :=
LIBS := -lSDL2 -lnx

include $(DEVKITPRO)/libnx/switch_rules
