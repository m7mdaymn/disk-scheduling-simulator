# Linux / macOS build (g++ or clang++).  Run from this folder:
#   make          build bin/disksim and bin/disksim_tests
#   make test     build and run the unit tests
#   make demo     run the scripted demo of every requirement (+ CSV/SVG export)
#   make run      start the interactive menu
#   make clean    remove build output

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
CPPFLAGS += -Iinclude

LIB_SRC  := $(shell find src -name '*.cpp' ! -name main.cpp)
LIB_OBJ  := $(LIB_SRC:%.cpp=build/%.o)
APP_OBJ  := build/src/main.o
TEST_SRC := $(wildcard tests/*.cpp)
TEST_OBJ := $(TEST_SRC:%.cpp=build/%.o)

.PHONY: all test demo run clean

all: bin/disksim bin/disksim_tests

bin/disksim: $(LIB_OBJ) $(APP_OBJ)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $^ -o $@

bin/disksim_tests: $(LIB_OBJ) $(TEST_OBJ)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

test: bin/disksim_tests
	./bin/disksim_tests

demo: bin/disksim
	./bin/disksim --demo --export

run: bin/disksim
	./bin/disksim

clean:
	rm -rf build bin results

-include $(LIB_OBJ:.o=.d) $(APP_OBJ:.o=.d) $(TEST_OBJ:.o=.d)
