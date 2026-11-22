# Cross-platform Makefile for LSC

# Platform detection
ifeq ($(OS),Windows_NT)
	PLATFORM = windows
else
	PLATFORM = $(shell uname -s)
endif

# Compiler and flags per platform
ifeq ($(PLATFORM),windows)
	CXX = cl
	CXXFLAGS = /std:c++17 /EHsc /Itest
	SUFFIX = .exe
else
	CXX = c++
	CXXFLAGS = -std=c++17 -pthread -Itest
	SUFFIX =
	RUN = ./
endif

# Targets
TARGET = lsc$(SUFFIX)
TEST_TARGET = test/tests$(SUFFIX)

.PHONY: all test clean

all: $(TARGET)

$(TARGET): ls.cpp
ifeq ($(PLATFORM),windows)
	$(CXX) $(CXXFLAGS) ls.cpp /Fe:$(TARGET)
else
	$(CXX) $(CXXFLAGS) ls.cpp -o $(TARGET)
endif

test: $(TEST_TARGET) | $(TARGET)
ifeq ($(PLATFORM),windows)
	$(TEST_TARGET)
else
	$(RUN)$(TEST_TARGET)
endif

$(TEST_TARGET): test/tests.cpp ls.cpp test/test.hpp
ifeq ($(PLATFORM),windows)
	$(CXX) $(CXXFLAGS) test/tests.cpp /Fe:$(TEST_TARGET)
else
	$(CXX) $(CXXFLAGS) test/tests.cpp -o $(TEST_TARGET)
endif

clean:
ifeq ($(PLATFORM),windows)
	-del /q $(TARGET)
	-del /q $(TEST_TARGET)
else
	rm -f $(TARGET) $(TEST_TARGET)
endif
