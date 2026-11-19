#pragma once

#include <huffman_code/huffman_code.h>
#include <vector_bit/vector_bit.h>
#include <huffman_tree/huffman_node.h>

typedef struct {
    const huffman_node_t *node; // the current node
    huffman_path_t *path;       // a list of edges in binary format to reach the current node (self->node)

                                // !!!ATTENTION: or a single edge 0 if the is_leaf(root)
                                // so having an edge with length 1 doesn't mean the node have childs
                                // it could be the root it-self thus always check node->childs[direction] != NULL
} pair_t;


// lifo< pair_t<huffman_node_t, path_t> > stack

#undef TYPENAME
#undef TYPEID
#define TYPEID pair
#define TYPENAME pair_t
#include <details/generics/gslinked_list/glifo.h>
#include <details/generics/gslinked_list/glifo.c>
#undef TYPENAME
#undef TYPEID
