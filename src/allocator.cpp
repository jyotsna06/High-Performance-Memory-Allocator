#include "allocator.hpp"
#include <sys/mman.h>
#include <unistd.h>
#include <cstring>

namespace alloc {

namespace {

inline std::size_t align_up(std::size_t size, std::size_t alignment) {
    return (size + alignment - 1) & ~(alignment - 1);
}

}  // namespace

// Size classes: 16, 32, 64, 128, 256, 512, 1024
static const std::size_t SIZE_CLASSES[] = {16, 32, 64, 128, 256, 512, 1024};

SegregatedAllocator::SegregatedAllocator()
    : allocation_count_(0)
    , deallocation_count_(0)
    , bytes_allocated_(0)
    , bytes_requested_(0) {
    std::memset(free_lists_, 0, sizeof(free_lists_));
    std::memset(blocks_, 0, sizeof(blocks_));
}

SegregatedAllocator::~SegregatedAllocator() {
    for (int i = 0; i < NUM_SIZE_CLASSES; ++i) {
        BlockHeader* block = blocks_[i];
        while (block) {
            BlockHeader* next = block->next;
            munmap(block, block->block_size);
            block = next;
        }
    }
}

int SegregatedAllocator::size_class_for(std::size_t size) const {
    for (int i = 0; i < NUM_SIZE_CLASSES; ++i) {
        if (size <= SIZE_CLASSES[i]) return i;
    }
    return -1;  // Large allocation
}

std::size_t SegregatedAllocator::size_for_class(int class_idx) const {
    return SIZE_CLASSES[class_idx];
}

void SegregatedAllocator::add_block_to_class(int class_idx) {
    const std::size_t chunk_size = size_for_class(class_idx);
    const std::size_t usable_chunk = align_up(chunk_size, sizeof(void*));
    const std::size_t num_chunks = (MIN_BLOCK_SIZE - sizeof(BlockHeader)) / usable_chunk;
    const std::size_t block_size = sizeof(BlockHeader) + num_chunks * usable_chunk;

    void* mem = mmap(nullptr, block_size, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) return;

    BlockHeader* header = static_cast<BlockHeader*>(mem);
    header->next = blocks_[class_idx];
    header->block_size = block_size;
    blocks_[class_idx] = header;

    char* base = reinterpret_cast<char*>(mem) + sizeof(BlockHeader);
    for (std::size_t i = 0; i < num_chunks; ++i) {
        FreeNode* node = reinterpret_cast<FreeNode*>(base + i * usable_chunk);
        node->next = free_lists_[class_idx];
        free_lists_[class_idx] = node;
    }
}

void* SegregatedAllocator::allocate_from_class(int class_idx) {
    if (!free_lists_[class_idx]) {
        add_block_to_class(class_idx);
        if (!free_lists_[class_idx]) return nullptr;
    }

    FreeNode* node = free_lists_[class_idx];
    free_lists_[class_idx] = node->next;
    return static_cast<void*>(node);
}

void* SegregatedAllocator::alloc_large(std::size_t size) {
    const std::size_t total_size = align_up(size + sizeof(BlockHeader), MIN_BLOCK_SIZE);
    void* mem = mmap(nullptr, total_size, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) return nullptr;

    BlockHeader* header = static_cast<BlockHeader*>(mem);
    header->block_size = total_size;
    return static_cast<char*>(mem) + sizeof(BlockHeader);
}

void SegregatedAllocator::free_large(void* ptr) {
    if (!ptr) return;
    BlockHeader* header = static_cast<BlockHeader*>(
        static_cast<char*>(ptr) - sizeof(BlockHeader));
    munmap(header, header->block_size);
}

void* SegregatedAllocator::allocate(std::size_t size) {
    if (size == 0) return nullptr;

    bytes_requested_ += size;
    const std::size_t aligned_size = align_up(size, sizeof(void*));

    int class_idx = size_class_for(aligned_size);
    void* ptr;

    if (class_idx >= 0) {
        ptr = allocate_from_class(class_idx);
        if (ptr) {
            bytes_allocated_ += size_for_class(class_idx);
            ++allocation_count_;
        }
    } else {
        ptr = alloc_large(aligned_size);
        if (ptr) {
            bytes_allocated_ += aligned_size + sizeof(BlockHeader);
            ++allocation_count_;
        }
    }
    return ptr;
}

void SegregatedAllocator::deallocate(void* ptr, std::size_t size) {
    if (!ptr) return;

    const std::size_t aligned_size = align_up(size, sizeof(void*));
    int class_idx = size_class_for(aligned_size);

    if (class_idx >= 0) {
        FreeNode* node = static_cast<FreeNode*>(ptr);
        node->next = free_lists_[class_idx];
        free_lists_[class_idx] = node;
    } else {
        free_large(ptr);
    }
    ++deallocation_count_;
}

SegregatedAllocator& get_allocator() {
    static SegregatedAllocator instance;
    return instance;
}

void* segregated_malloc(std::size_t size) {
    return get_allocator().allocate(size);
}

void segregated_free(void* ptr, std::size_t size) {
    get_allocator().deallocate(ptr, size);
}

}  // namespace alloc
