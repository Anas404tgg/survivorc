#ifndef MEMORY_H
#define MEMORY_H

#include <stdbool.h>
#include <stddef.h>

typedef struct MemoryNode {
    void *ptr;
    struct MemoryNode *next;
} MemoryNode;

typedef struct MemoryTracker {
    MemoryNode *head;
    size_t allocation_count;
} MemoryTracker;

bool memory_init(MemoryTracker *tracker);
void *memory_alloc(MemoryTracker *tracker, size_t size);
void *memory_realloc(MemoryTracker *tracker, void *ptr, size_t size);
void memory_free(MemoryTracker *tracker, void *ptr);
void memory_destroy(MemoryTracker *tracker);
size_t memory_active_allocations(const MemoryTracker *tracker);

#endif
