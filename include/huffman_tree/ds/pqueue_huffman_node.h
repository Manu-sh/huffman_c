/*
    PRIORITY_QUEUE<huffman_node_t *>
*/


#pragma once

#include <huffman_tree/huffman_node.h>

#undef TYPENAME
#undef TYPEID
#undef CLASSNAME

#define TYPEID huffman_node
#define TYPENAME huffman_node_t *
#define CLASSNAME pqueue

#include <details/generics/gbinary_heap/gbinary_heap.h>
#include <details/generics/gbinary_heap/gbinary_heap.c>

#undef TYPENAME
#undef TYPEID


//typedef pqueue_huffman_node pqueue_huffman_node;
