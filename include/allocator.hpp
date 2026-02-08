#ifndef SEGREGATED_ALLOCATOR_HPP
#define SEGREGATED_ALLOCATOR_HPP

#include <cstddef>
#include <cstdint>

namespace alloc {

/**
 * High-performance segregated free list allocator.
 * Optimized for small-object allocation with O(1) alloc/free.
 * Uses per-size-class free lists for fast path allocation.
 */
class SegregatedAllocator {
public:
    SegregatedAllocator();
    ~SegregatedAllocator();

    // Non-copyable, non-movable
    SegregatedAllocator(const SegregatedAllocator&) = delete;
    SegregatedAllocator& operator=(const SegregatedAllocator&) = delete;

    void* allocate(std::size_t size);
    void deallocate(void* ptr, std::size_t size);

    // Statistics (for benchmarking/debugging)
    std::size_t get_allocation_count() const { return allocation_count_; }
    std::size_t get_deallocation_count() const { return deallocation_count_; }
    std::size_t get_bytes_allocated() const { return bytes_allocated_; }
    std::size_t get_bytes_requested() const { return bytes_requested_; }

private:
    static constexpr std::size_t MIN_BLOCK_SIZE = 4096;  // 4KB per slab
    static constexpr std::size_t MAX_SMALL_SIZE = 512;   // Max size for segregated lists
    static constexpr std::size_t ALIGNMENT = 16;
    static constexpr int NUM_SIZE_CLASSES = 7;           // 16, 32, 64, 128, 256, 512, 1024

    struct FreeNode {
        FreeNode* next;
    };

    struct BlockHeader {
        BlockHeader* next;
        std::size_t block_size;
    };

    FreeNode* free_lists_[NUM_SIZE_CLASSES];
    BlockHeader* blocks_[NUM_SIZE_CLASSES];

    std::size_t allocation_count_;
    std::size_t deallocation_count_;
    std::size_t bytes_allocated_;
    std::size_t bytes_requested_;

    int size_class_for(std::size_t size) const;
    std::size_t size_for_class(int class_idx) const;
    void* allocate_from_class(int class_idx);
    void add_block_to_class(int class_idx);
    void* alloc_large(std::size_t size);
    void free_large(void* ptr);
};

// Singleton instance for convenient use
SegregatedAllocator& get_allocator();

// C-style interface for easy benchmarking
void* segregated_malloc(std::size_t size);
void segregated_free(void* ptr, std::size_t size);

}  // namespace alloc

#endif  // SEGREGATED_ALLOCATOR_HPP
