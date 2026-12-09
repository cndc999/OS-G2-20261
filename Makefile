CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g
SRC      = $(wildcard src/*.cpp)

myshell: $(SRC) src/shell.hpp
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

test: myshell
	sh tests/compare.sh

clean:
	rm -f myshell

.PHONY: test clean
