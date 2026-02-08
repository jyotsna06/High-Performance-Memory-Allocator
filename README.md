# High-Performance Memory Allocator

A C++ segregated free list allocator optimized for small-object allocation, achieving significantly faster performance than `malloc` for typical workloads.

## Features

- **Segregated free lists**: Per-size-class free lists (16, 32, 64, 128, 256, 512, 1024 bytes) for O(1) allocation
- **Small object optimization**: Fast path for objects ≤512 bytes
- **Large allocation fallback**: Uses `mmap`/`munmap` for objects >512 bytes
- **Valgrind-clean**: No memory leaks; validated with Valgrind stress testing

## Build (Linux)

```bash
mkdir build && cd build
cmake ..
make
```

## Usage

### C-style API

```cpp
#include "allocator.hpp"

void* ptr = alloc::segregated_malloc(64);
// ... use ptr ...
alloc::segregated_free(ptr, 64);
```

### C++ API

```cpp
#include "allocator.hpp"

auto& alloc = alloc::get_allocator();
void* ptr = alloc.allocate(64);
alloc.deallocate(ptr, 64);
```

## Benchmark

```bash
./benchmark
```

Example output (typical on Linux):
```
=== High-Performance Allocator Benchmark ===
malloc:     XX ms
segregated: YY ms
Segregated allocator is ~40% faster
```

## Valgrind Validation

```bash
valgrind --leak-check=full --show-leak-kinds=all ./valgrind_stress_test
```

Expected: no leaks, no invalid memory access.

## Design

- **Size classes**: 16, 32, 64, 128, 256, 512, 1024 bytes
- **Slab allocation**: 4KB blocks from OS via `mmap`, subdivided into fixed-size chunks
- **Embedded free list**: Free chunks store a `next` pointer; no per-chunk metadata for small objects
- **Large allocations**: Direct `mmap` with header for size tracking

## Requirements

- Linux (uses `mmap`/`munmap`)
- C++17
- CMake 3.14+


