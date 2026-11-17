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


// TODO: levare il fatto che è globale

typedef struct {
   vector_gc_entries *entries;
} gc_t;

#define gc_cast(_FREE_FN_)((release_memory_t)_FREE_FN_)

gc_t * gc_new() {

    gc_t *self;

    if (!(self = malloc(sizeof(gc_t))))
        return NULL;

    if (!(self->entries = vector_gc_entries_new())) {
        free(self);
        return NULL;
    }

    return self;
}

void * gc_add(gc_t *self, void *ptr, release_memory_t free_fn) {
    assert(free_fn);
    vector_gc_entries_push_back(self->entries, (gc_entry_t){.ptr = ptr, .free_fn = free_fn});
    return ptr;
}

void gc_flush(gc_t *self) {

    while (!vector_gc_entries_is_empty(self->entries)) {
        gc_entry_t entry = vector_gc_entries_pop_back(self->entries);
        printf("free_fn(%p)\n", entry.ptr);
        entry.free_fn(entry.ptr);
    }

    vector_gc_entries_shrink_to_fit(self->entries);
}


void gc_free(gc_t *self) {
    gc_flush(self);
    vector_gc_entries_free(self->entries);
    free(self);
}
