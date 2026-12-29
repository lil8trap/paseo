CXX ?= c++
CXXFLAGS ?= -O3 -Wall -Wextra -Wpedantic
FLAGS = $(CXXFLAGS) -std=c++20 -Isrc
HEADERS = src/math.hpp src/rig.hpp src/crowd.hpp src/scene.hpp
ZIG ?= zig

.PHONY: all test bench web clean
all: build/paseo_bench build/engine_tests

build:
	mkdir -p build

build/paseo_bench: src/bench.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) src/bench.cpp -o $@

build/engine_tests: tests/engine_tests.cpp src/avatars.cpp src/plaza.cpp $(HEADERS) | build
	$(CXX) $(FLAGS) tests/engine_tests.cpp src/avatars.cpp src/plaza.cpp -o $@

test: build/engine_tests
	./build/engine_tests

bench: build/paseo_bench
	./build/paseo_bench

web:
	ZIG="$(ZIG)" python3 tools/pack.py

clean:
	rm -rf build
