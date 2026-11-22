# Cross-platform Makefile for LSC

# Platform detection
ifeq ($(OS),Windows_NT)
	PLATFORM = windows
else
	PLATFORM = $(shell uname -s)
endif

# Targets
TARGET = lsc.exe
TEST_TARGET = test/tests.exe

.PHONY: all test clean

all: $(TARGET)

$(TARGET): ls.cpp
ifeq ($(PLATFORM),windows)
	msbuild lsc.vcxproj /p:Configuration=Debug /p:Platform=x64
else
	c++ -std=c++17 -pthread ls.cpp -o lsc
endif

test: $(TEST_TARGET) | $(TARGET)
ifeq ($(PLATFORM),windows)
	$(TEST_TARGET)
else
	./lsc_tests
endif

$(TEST_TARGET): test/tests.cpp ls.cpp test/test.hpp
ifeq ($(PLATFORM),windows)
	msbuild test\lsc_tests.vcxproj /p:Configuration=Debug /p:Platform=x64
else
	c++ -std=c++17 -pthread -I test test/tests.cpp -o lsc_tests
endif

clean:
ifeq ($(PLATFORM),windows)
	-del /q $(TARGET)
	-del /q $(TEST_TARGET)
else
	rm -f lsc lsc_tests
endif
