#pragma once

#include <huffman_node.h>

#undef TYPENAME
#undef TYPEID

#define TYPEID huffman_node
#define TYPENAME huffman_node_t *

#include <details/generics/gvector/gvector.h>
#include <details/generics/gvector/gvector.c>

#undef TYPENAME
#undef TYPEID
