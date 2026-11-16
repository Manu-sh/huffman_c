#pragma once
#include <assert.h>
#include <stdlib.h>


typedef void (*release_memory_t)(void *);

typedef struct {
    void *ptr;
    release_memory_t free_fn;
} gc_entry_t;

#undef TYPENAME
#undef TYPEID

#define TYPEID gc_entries
#define TYPENAME gc_entry_t

#include <details/generics/gvector/gvector.h>
#include <details/generics/gvector/gvector.c>

#undef TYPENAME
#undef TYPEID


struct {
   vector_gc_entries *entries;
} garbage_collector = {
    .entries = NULL
};

#define gc_cast(_FREE_FN_)((release_memory_t)_FREE_FN_)

void gc_init() {
    assert(!garbage_collector.entries);
    garbage_collector.entries = vector_gc_entries_new();
}

void * gc_add(void *ptr, release_memory_t free_fn) {

    assert(free_fn);
    vector_gc_entries_push_back(garbage_collector.entries, (gc_entry_t){.ptr = ptr, .free_fn = free_fn});
    return ptr;
}

void gc_free_all() {

    while (!vector_gc_entries_is_empty(garbage_collector.entries)) {
        gc_entry_t entry = vector_gc_entries_pop_back(garbage_collector.entries);
        entry.free_fn(entry.ptr);
    }

    vector_gc_entries_shrink_to_fit(garbage_collector.entries);
}


void gc_deinit() {
    gc_free_all();
    vector_gc_entries_free(garbage_collector.entries);
}
