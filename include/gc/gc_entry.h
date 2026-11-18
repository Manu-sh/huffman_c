#pragma once

typedef void (*release_memory_t)(void *);

typedef struct {
    void *ptr;
    release_memory_t free_fn;
} gc_entry_t;
