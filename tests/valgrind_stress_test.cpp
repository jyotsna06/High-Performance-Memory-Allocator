/**
 * Valgrind stress test for the segregated allocator.
 * Run with: valgrind --leak-check=full --show-leak-kinds=all ./valgrind_stress_test
 */
#include "../include/allocator.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <cstring>
#include <algorithm>

struct Record {
    void* ptr;
    std::size_t size;
};

void test_basic_alloc_free() {
    std::cout << "Test 1: Basic alloc/free... ";
    for (int i = 0; i < 1000; ++i) {
        void* p = alloc::segregated_malloc(64);
        if (p) {
            std::memset(p, 0xDE, 64);
            alloc::segregated_free(p, 64);
        }
    }
    std::cout << "OK\n";
}

void test_various_sizes() {
    std::cout << "Test 2: Various sizes (8-512)... ";
    std::vector<std::size_t> sizes = {8, 16, 32, 64, 128, 256, 512};
    for (auto size : sizes) {
        void* p = alloc::segregated_malloc(size);
        if (p) {
            std::memset(p, 0, size);
            alloc::segregated_free(p, size);
        }
    }
    std::cout << "OK\n";
}

void test_stress_random() {
    std::cout << "Test 3: Random stress (10000 ops)... ";
    std::mt19937 rng(0);
    std::uniform_int_distribution<int> size_dist(1, 512);
    std::vector<Record> live;

    for (int i = 0; i < 10000; ++i) {
        if (live.empty() || (rng() % 3 != 0)) {
            std::size_t size = size_dist(rng);
            void* p = alloc::segregated_malloc(size);
            if (p) {
                std::memset(p, 0xAB, size);
                live.push_back({p, size});
            }
        } else {
            size_t idx = rng() % live.size();
            alloc::segregated_free(live[idx].ptr, live[idx].size);
            live[idx] = live.back();
            live.pop_back();
        }
    }
    for (auto& r : live) {
        alloc::segregated_free(r.ptr, r.size);
    }
    std::cout << "OK\n";
}

void test_large_allocations() {
    std::cout << "Test 4: Large allocations (>512 bytes)... ";
    for (std::size_t size : {1024, 4096, 8192}) {
        void* p = alloc::segregated_malloc(size);
        if (p) {
            std::memset(p, 0, size);
            alloc::segregated_free(p, size);
        }
    }
    std::cout << "OK\n";
}

void test_null_and_zero() {
    std::cout << "Test 5: Edge cases (null, zero size)... ";
    void* p = alloc::segregated_malloc(0);
    (void)p;  // May be null
    alloc::segregated_free(nullptr, 0);  // Should not crash
    std::cout << "OK\n";
}

void test_write_after_alloc() {
    std::cout << "Test 6: Write entire allocation... ";
    for (std::size_t size : {16, 64, 256}) {
        void* p = alloc::segregated_malloc(size);
        if (p) {
            unsigned char* bytes = static_cast<unsigned char*>(p);
            for (std::size_t i = 0; i < size; ++i) {
                bytes[i] = static_cast<unsigned char>(i & 0xFF);
            }
            alloc::segregated_free(p, size);
        }
    }
    std::cout << "OK\n";
}

void test_rapid_alloc_free() {
    std::cout << "Test 7: Rapid alloc/free burst... ";
    std::vector<void*> ptrs;
    for (int i = 0; i < 5000; ++i) {
        ptrs.push_back(alloc::segregated_malloc(32));
    }
    for (void* p : ptrs) {
        alloc::segregated_free(p, 32);
    }
    std::cout << "OK\n";
}

void test_reuse_after_free() {
    std::cout << "Test 8: Reuse after free (same size class)... ";
    void* p1 = alloc::segregated_malloc(64);
    alloc::segregated_free(p1, 64);
    void* p2 = alloc::segregated_malloc(64);
    if (p2) {
        std::memset(p2, 0, 64);
        alloc::segregated_free(p2, 64);
    }
    std::cout << "OK\n";
}

int main() {
    std::cout << "=== Valgrind Stress Test ===\n";
    std::cout << "Run with: valgrind --leak-check=full --show-leak-kinds=all ./valgrind_stress_test\n\n";

    test_basic_alloc_free();
    test_various_sizes();
    test_stress_random();
    test_large_allocations();
    test_null_and_zero();
    test_write_after_alloc();
    test_rapid_alloc_free();
    test_reuse_after_free();

    std::cout << "\nAll tests passed. Valgrind should report no leaks.\n";
    return 0;
}
