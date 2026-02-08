cmake_minimum_required(VERSION 3.14)
project(HighPerformanceAllocator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Allocator library
add_library(allocator STATIC
    src/allocator.cpp
)
target_include_directories(allocator PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_options(allocator PRIVATE -Wall -Wextra -O3)

# Benchmark executable
add_executable(benchmark src/benchmark.cpp)
target_link_libraries(benchmark PRIVATE allocator)
target_compile_options(benchmark PRIVATE -Wall -Wextra -O3)

# Valgrind stress test
add_executable(valgrind_stress_test tests/valgrind_stress_test.cpp)
target_link_libraries(valgrind_stress_test PRIVATE allocator)
target_compile_options(valgrind_stress_test PRIVATE -Wall -Wextra -O2 -g)

# Run valgrind: valgrind --leak-check=full ./valgrind_stress_test
