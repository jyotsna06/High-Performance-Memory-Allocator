#include "allocator.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <vector>
#include <cstdlib>
#include <cstring>

using namespace std::chrono;

constexpr int NUM_ITERATIONS = 100000;
constexpr int NUM_WARMUP = 10000;

struct Allocation {
    void* ptr;
    std::size_t size;
};

double run_malloc_benchmark(int iterations) {
    std::vector<Allocation> allocs;
    allocs.reserve(iterations);

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> size_dist(8, 256);

    auto start = high_resolution_clock::now();
    for (int i = 0; i < iterations; ++i) {
        std::size_t size = size_dist(rng);
        void* ptr = malloc(size);
        if (ptr) {
            std::memset(ptr, 0xAB, size);  // Simulate initialization
            allocs.push_back({ptr, size});
        }
    }
    for (auto& a : allocs) {
        free(a.ptr);
    }
    auto end = high_resolution_clock::now();
    return duration<double, std::milli>(end - start).count();
}

double run_segregated_benchmark(int iterations) {
    std::vector<Allocation> allocs;
    allocs.reserve(iterations);

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> size_dist(8, 256);

    auto start = high_resolution_clock::now();
    for (int i = 0; i < iterations; ++i) {
        std::size_t size = size_dist(rng);
        void* ptr = alloc::segregated_malloc(size);
        if (ptr) {
            std::memset(ptr, 0xAB, size);
            allocs.push_back({ptr, size});
        }
    }
    for (auto& a : allocs) {
        alloc::segregated_free(a.ptr, a.size);
    }
    auto end = high_resolution_clock::now();
    return duration<double, std::milli>(end - start).count();
}

void run_mixed_pattern_benchmark() {
    std::cout << "\n--- Mixed alloc/free pattern (interleaved) ---\n";
    std::mt19937 rng(123);
    std::uniform_int_distribution<int> size_dist(16, 128);
    std::uniform_int_distribution<int> action_dist(0, 1);

    std::vector<Allocation> live_malloc, live_segregated;
    const int ops = 50000;

    // malloc
    auto start_m = high_resolution_clock::now();
    for (int i = 0; i < ops; ++i) {
        if (action_dist(rng) || live_malloc.empty()) {
            std::size_t size = size_dist(rng);
            void* ptr = malloc(size);
            if (ptr) {
                std::memset(ptr, 0, size);
                live_malloc.push_back({ptr, size});
            }
        } else {
            auto idx = rng() % live_malloc.size();
            free(live_malloc[idx].ptr);
            live_malloc[idx] = live_malloc.back();
            live_malloc.pop_back();
        }
    }
    for (auto& a : live_malloc) free(a.ptr);
    auto end_m = high_resolution_clock::now();
    double time_m = duration<double, std::milli>(end_m - start_m).count();

    // segregated
    auto start_s = high_resolution_clock::now();
    for (int i = 0; i < ops; ++i) {
        if (action_dist(rng) || live_segregated.empty()) {
            std::size_t size = size_dist(rng);
            void* ptr = alloc::segregated_malloc(size);
            if (ptr) {
                std::memset(ptr, 0, size);
                live_segregated.push_back({ptr, size});
            }
        } else {
            auto idx = rng() % live_segregated.size();
            alloc::segregated_free(live_segregated[idx].ptr, live_segregated[idx].size);
            live_segregated[idx] = live_segregated.back();
            live_segregated.pop_back();
        }
    }
    for (auto& a : live_segregated) alloc::segregated_free(a.ptr, a.size);
    auto end_s = high_resolution_clock::now();
    double time_s = duration<double, std::milli>(end_s - start_s).count();

    std::cout << "malloc:     " << time_m << " ms\n";
    std::cout << "segregated: " << time_s << " ms\n";
    std::cout << "Speedup:    " << (time_m / time_s * 100 - 100) << "% faster\n";
}

int main() {
    std::cout << "=== High-Performance Allocator Benchmark ===\n";
    std::cout << "Small objects (8-256 bytes), " << NUM_ITERATIONS << " alloc+free pairs\n\n";

    // Warmup
    run_malloc_benchmark(NUM_WARMUP);
    run_segregated_benchmark(NUM_WARMUP);

    // Benchmark malloc
    double malloc_time = 0;
    for (int run = 0; run < 5; ++run) {
        malloc_time += run_malloc_benchmark(NUM_ITERATIONS);
    }
    malloc_time /= 5;

    // Benchmark segregated
    double segregated_time = 0;
    for (int run = 0; run < 5; ++run) {
        segregated_time += run_segregated_benchmark(NUM_ITERATIONS);
    }
    segregated_time /= 5;

    std::cout << "--- Batch alloc/free (5 runs avg) ---\n";
    std::cout << "malloc:     " << malloc_time << " ms\n";
    std::cout << "segregated: " << segregated_time << " ms\n";
    double speedup_pct = (malloc_time / segregated_time - 1.0) * 100;
    std::cout << "Segregated allocator is " << speedup_pct << "% faster\n";

    run_mixed_pattern_benchmark();

    std::cout << "\nDone.\n";
    return 0;
}
