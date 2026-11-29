CXXFLAGS ?= -O3 -Wall -Wextra -std=c++11

ifeq ($(OS),Windows_NT)
SHELL := cmd.exe
.SHELLFLAGS := /d /c
TARGET := memory_latency.exe
REMOVE_TARGET := if exist $(TARGET) del /q $(TARGET)
else
TARGET := memory_latency
REMOVE_TARGET := $(RM) $(TARGET)
endif

.PHONY: all clean

all: $(TARGET)

$(TARGET): memory_latency.cpp measure.cpp memory_latency.h measure.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) -o $@ memory_latency.cpp measure.cpp $(LDLIBS)

clean:
	$(REMOVE_TARGET)
