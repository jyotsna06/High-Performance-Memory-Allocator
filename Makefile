# Linux-only (uses mmap/munmap)
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude -O3
CXXFLAGS_DEBUG = -std=c++17 -Wall -Wextra -Iinclude -O2 -g

all: benchmark valgrind_stress_test

allocator.o: src/allocator.cpp include/allocator.hpp
	$(CXX) $(CXXFLAGS) -c src/allocator.cpp -o allocator.o

benchmark: src/benchmark.cpp allocator.o
	$(CXX) $(CXXFLAGS) src/benchmark.cpp allocator.o -o benchmark

valgrind_stress_test: tests/valgrind_stress_test.cpp allocator.o
	$(CXX) $(CXXFLAGS_DEBUG) tests/valgrind_stress_test.cpp allocator.o -o valgrind_stress_test

valgrind: valgrind_stress_test
	valgrind --leak-check=full --show-leak-kinds=all ./valgrind_stress_test

clean:
	rm -f allocator.o benchmark valgrind_stress_test

.PHONY: all clean valgrind
