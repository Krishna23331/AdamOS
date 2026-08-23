#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

#define PAGE_SIZE 4096

typedef struct {
    size_t total_memory_bytes;
    size_t total_heap_bytes;
    size_t used_heap_bytes;
    size_t free_heap_bytes;
    size_t alloc_count;
    size_t free_count;
} memory_stats_t;

void memory_init(uint32_t multiboot_magic, void *multiboot_info);

// Heap allocation
void *kmalloc(size_t size);
void *kcalloc(size_t num, size_t size);
void *krealloc(void *ptr, size_t new_size);
void  kfree(void *ptr);

// Memory info
void memory_get_stats(memory_stats_t *stats);

#endif /* MEMORY_H */
