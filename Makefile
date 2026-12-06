# Cross-platform Makefile for LSC

# Platform detection
ifeq ($(OS),Windows_NT)
	PLATFORM = windows
else
	PLATFORM = $(shell uname -s)
endif

# Targets
TARGET = x64\Release\lsc.exe
DEBUG_TARGET = x64\Debug\lsc.exe
TEST_TARGET = x64\Debug\lsc_tests.exe

.PHONY: all test clean

all: $(TARGET)

test: $(TEST_TARGET)

debug: $(DEBUG_TARGET)

$(TARGET): ls.cpp
ifeq ($(PLATFORM),windows)
	msbuild lsc.vcxproj /p:Configuration=Release /p:Platform=x64
	cd x64/Release; install lsc.exe
else
	c++ -std=c++17 -pthread ls.cpp -o lsc
endif

$(DEBUG_TARGET): ls.cpp
ifeq ($(PLATFORM),windows)
	msbuild lsc.vcxproj /p:Configuration=Debug /p:Platform=x64
else
	c++ -std=c++17 -pthread ls.cpp -o lsc
endif


test: $(TEST_TARGET) | $(DEBUG_TARGET)
ifeq ($(PLATFORM),windows)
	.\$(TEST_TARGET)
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
	-del /q $(TARGET) x64\Release\lsc.pdb $(TEST_TARGET) x64\Debug\lsc_tests.pdb
else
	rm -f lsc lsc_tests
endif
