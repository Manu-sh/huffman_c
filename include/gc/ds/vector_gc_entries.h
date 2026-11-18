/*
    VECTOR<gc_entry_t>
*/

#pragma once
#include <gc/gc_entry.h>

#undef TYPENAME
#undef TYPEID

#define TYPEID gc_entries
#define TYPENAME gc_entry_t

#include <details/generics/gvector/gvector.h>

#undef TYPENAME
#undef TYPEID
