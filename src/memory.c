#include "memory.h"

#include <stdlib.h>

bool memory_init(MemoryTracker *tracker)
{
    if (tracker == NULL) {
        return false;
    }

    tracker->head = NULL;
    tracker->allocation_count = 0U;
    return true;
}

void *memory_alloc(MemoryTracker *tracker, size_t size)
{
    if (tracker == NULL) {
        return NULL;
    }

    if (size == 0U) {
        size = 1U;
    }

    void *raw_ptr = malloc(size);
    if (raw_ptr == NULL) {
        return NULL;
    }

    MemoryNode *node = (MemoryNode *)malloc(sizeof(*node));
    if (node == NULL) {
        free(raw_ptr);
        return NULL;
    }

    node->ptr = raw_ptr;
    node->next = tracker->head;
    tracker->head = node;
    tracker->allocation_count++;

    return raw_ptr;
}

void *memory_realloc(MemoryTracker *tracker, void *ptr, size_t size)
{
    if (tracker == NULL) {
        return NULL;
    }

    if (ptr == NULL) {
        return memory_alloc(tracker, size);
    }

    if (size == 0U) {
        memory_free(tracker, ptr);
        return NULL;
    }

    MemoryNode *node = tracker->head;
    while (node != NULL && node->ptr != ptr) {
        node = node->next;
    }

    if (node == NULL) {
        return NULL;
    }

    void *new_ptr = realloc(ptr, size);
    if (new_ptr == NULL) {
        return NULL;
    }

    node->ptr = new_ptr;
    return new_ptr;
}

void memory_free(MemoryTracker *tracker, void *ptr)
{
    if (tracker == NULL || ptr == NULL) {
        return;
    }

    MemoryNode *previous = NULL;
    MemoryNode *current = tracker->head;

    while (current != NULL && current->ptr != ptr) {
        previous = current;
        current = current->next;
    }

    if (current == NULL) {
        return;
    }

    if (previous == NULL) {
        tracker->head = current->next;
    } else {
        previous->next = current->next;
    }

    free(current->ptr);
    free(current);

    if (tracker->allocation_count > 0U) {
        tracker->allocation_count--;
    }
}

void memory_destroy(MemoryTracker *tracker)
{
    if (tracker == NULL) {
        return;
    }

    MemoryNode *current = tracker->head;
    while (current != NULL) {
        MemoryNode *next = current->next;
        free(current->ptr);
        free(current);
        current = next;
    }

    tracker->head = NULL;
    tracker->allocation_count = 0U;
}

size_t memory_active_allocations(const MemoryTracker *tracker)
{
    if (tracker == NULL) {
        return 0U;
    }

    return tracker->allocation_count;
}
