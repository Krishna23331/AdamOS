#include "memory.h"
#include "string.h"
#include "serial.h"

extern uint32_t _kernel_start;
extern uint32_t _kernel_end;

#ifndef HEAP_KB
#define HEAP_KB (16 * 1024)          // default: 16 MB (x86 behaviour)
#endif
#define HEAP_SIZE (HEAP_KB * 1024)

#ifdef __riscv
#include "platform.h"
#endif
#define ALIGN4(x) (((((x) - 1) >> 2) << 2) + 4)
#define ALIGN8(x) (((((x) - 1) >> 3) << 3) + 8)

typedef struct heap_block {
    size_t size;                // Size of usable data (excluding header)
    bool is_free;
    struct heap_block *next;
    struct heap_block *prev;
} heap_block_t;

#define BLOCK_HEADER_SIZE (sizeof(heap_block_t))

static uint8_t *heap_start = NULL;
static heap_block_t *head_block = NULL;
static memory_stats_t mem_stats;

void memory_init(uint32_t multiboot_magic, void *multiboot_info) {
    (void)multiboot_magic;
    (void)multiboot_info;

    // Start heap right after kernel image end, aligned to 4KB
    uintptr_t k_end = (uintptr_t)&_kernel_end;
    k_end = (k_end + 4095) & ~4095;
    heap_start = (uint8_t *)k_end;

    head_block = (heap_block_t *)heap_start;
    head_block->size = HEAP_SIZE - BLOCK_HEADER_SIZE;
    head_block->is_free = true;
    head_block->next = NULL;
    head_block->prev = NULL;

    memset(&mem_stats, 0, sizeof(memory_stats_t));
    mem_stats.total_memory_bytes = 64 * 1024 * 1024; // 64 MB minimum baseline
#ifdef __riscv
    mem_stats.total_memory_bytes = RAM_SIZE_BYTES;
#endif
    mem_stats.total_heap_bytes = HEAP_SIZE;
    mem_stats.free_heap_bytes = head_block->size;
    mem_stats.used_heap_bytes = 0;

    serial_printf("[MEMORY] Heap initialized at 0x%x - 0x%x (%d KB).\n",
                  (uint32_t)heap_start, (uint32_t)(heap_start + HEAP_SIZE), HEAP_SIZE / 1024);
}

void *kmalloc(size_t size) {
    if (size == 0) return NULL;

    size = ALIGN8(size);
    heap_block_t *curr = head_block;

    while (curr != NULL) {
        if (curr->is_free && curr->size >= size) {
            // Can we split this block?
            if (curr->size >= size + BLOCK_HEADER_SIZE + 16) {
                heap_block_t *new_block = (heap_block_t *)((uint8_t *)curr + BLOCK_HEADER_SIZE + size);
                new_block->size = curr->size - size - BLOCK_HEADER_SIZE;
                new_block->is_free = true;
                new_block->next = curr->next;
                new_block->prev = curr;

                if (curr->next) {
                    curr->next->prev = new_block;
                }
                curr->next = new_block;
                curr->size = size;
            }

            curr->is_free = false;
            mem_stats.used_heap_bytes += curr->size;
            mem_stats.free_heap_bytes -= curr->size;
            mem_stats.alloc_count++;

            return (void *)((uint8_t *)curr + BLOCK_HEADER_SIZE);
        }
        curr = curr->next;
    }

    serial_printf("[MEMORY WARNING] Out of kernel heap! Failed to allocate %d bytes.\n", size);
    return NULL;
}

void *kcalloc(size_t num, size_t size) {
    size_t total = num * size;
    void *ptr = kmalloc(total);
    if (ptr) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void *krealloc(void *ptr, size_t new_size) {
    if (!ptr) return kmalloc(new_size);
    if (new_size == 0) {
        kfree(ptr);
        return NULL;
    }

    heap_block_t *block = (heap_block_t *)((uint8_t *)ptr - BLOCK_HEADER_SIZE);
    if (block->size >= new_size) {
        return ptr;
    }

    void *new_ptr = kmalloc(new_size);
    if (new_ptr) {
        memcpy(new_ptr, ptr, block->size);
        kfree(ptr);
    }
    return new_ptr;
}

void kfree(void *ptr) {
    if (!ptr) return;

    heap_block_t *block = (heap_block_t *)((uint8_t *)ptr - BLOCK_HEADER_SIZE);
    if (block->is_free) return;

    block->is_free = true;
    mem_stats.used_heap_bytes -= block->size;
    mem_stats.free_heap_bytes += block->size;
    mem_stats.free_count++;

    // Coalesce with next block if free
    if (block->next && block->next->is_free) {
        block->size += BLOCK_HEADER_SIZE + block->next->size;
        block->next = block->next->next;
        if (block->next) {
            block->next->prev = block;
        }
    }

    // Coalesce with prev block if free
    if (block->prev && block->prev->is_free) {
        block->prev->size += BLOCK_HEADER_SIZE + block->size;
        block->prev->next = block->next;
        if (block->next) {
            block->next->prev = block->prev;
        }
    }
}

void memory_get_stats(memory_stats_t *stats) {
    if (stats) {
        *stats = mem_stats;
    }
}
