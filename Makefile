CXX      = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Isrc
HEADERS  = $(wildcard src/*.h)

shell: src/shell.cpp src/parser.cpp src/mode.cpp src/builtins.cpp src/history.cpp $(HEADERS)
				$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o $@

build/test_parser: tests/test_parser.cpp src/parser.cpp $(HEADERS)
				mkdir -p build
				$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o $@

build/test_shell: tests/test_shell.cpp
				mkdir -p build
				$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o $@

test: shell build/test_parser build/test_shell
				./build/test_parser
				./build/test_shell

clean:
				rm -rf build shell

.PHONY: test clean
