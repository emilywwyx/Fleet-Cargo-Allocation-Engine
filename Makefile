CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Iinclude
SRC := src/main.cpp src/cargo.cpp src/fleet.cpp src/ship.cpp src/utils.cpp
TEST_SRC := tests/smoke_test.cpp src/cargo.cpp src/fleet.cpp src/ship.cpp src/utils.cpp

.PHONY: all run test clean

all: fleet_allocator

fleet_allocator: $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

run: fleet_allocator
	./fleet_allocator data/ships_demo.txt data/cargo_demo.txt

test: smoke_test
	./smoke_test

smoke_test: $(TEST_SRC)
	$(CXX) $(CXXFLAGS) $(TEST_SRC) -o $@

clean:
	rm -f fleet_allocator smoke_test
