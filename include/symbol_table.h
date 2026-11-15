#pragma once
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <utils.h>

#include <vector_bit/vector_bit.h>
#include "huffman_node.h"
#include "huffman_tree.h"

#define MAX_SYMBOLS 256 // a byte can store 256 different symbols

// vector<bits>[256] -> map[sym] = huffman_code
typedef struct {
    vector_bit *huffman_code[MAX_SYMBOLS];
} symbol_table_t;



symbol_table_t * symbol_table_new() {

    symbol_table_t *self = malloc(sizeof(symbol_table_t));

    if (UNLIKELY(!self))
        return NULL;

    for (int_fast16_t i = 0; i < MAX_SYMBOLS; ++i) {
        self->huffman_code[i] = vector_bit_new();

        if (UNLIKELY(!self->huffman_code[i])) {
            while (--i >= 0) vector_bit_free(self->huffman_code[i]);
            free(self);
            return NULL;
        }
    }

    return self;
}


void symbol_table_free(symbol_table_t *self) {

    for (int_fast16_t i = 0; i < MAX_SYMBOLS; ++i) {
        vector_bit_free(self->huffman_code[i]);
        self->huffman_code[i] = NULL;
    }

    free(self);
}


// TODO: retval vector<huffman_code[256]>
typedef struct {
    huffman_node_t *node;
    vector_bit *path;
} pair_t;


#undef TYPENAME
#undef TYPEID

#define TYPEID pair
#define TYPENAME pair_t

#include <details/generics/gslinked_list/glifo.h>
#include <details/generics/gslinked_list/glifo.h>

#undef TYPENAME
#undef TYPEID

#include <vector/vector_void_ptr.h>

symbol_table_t * symbol_table_from_huffman_tree(huffman_tree_t *tree) {


    huffman_node_t *root = tree->root;

    symbol_table_t *symbol_table = symbol_table_new();
    vector_bit **huffman_code = symbol_table->huffman_code;

    if (huffman_node_is_leaf(root)) {
        vector_bit_push(huffman_code[root->symbol], CHILD_LEFT);
        return symbol_table;
    }


    // TODO: questa roba è il male
    lifo_pair *open = lifo_pair_new(); // a stack

    vector_void_ptr *gc = vector_void_ptr_new();

    vector_void_ptr_push_back(gc, vector_bit_new());

    for (lifo_pair_push(open, (pair_t){root, vector_void_ptr_back(gc)}); !lifo_pair_is_empty(open);) {

        pair_t pair_node_path = lifo_pair_pop(open); // path is a list of edges in binary (left=0, right=1)
        huffman_node_t *node = pair_node_path.node;
        vector_bit     *path = pair_node_path.path;

        if (huffman_node_is_leaf(node)) {
            vector_bit_cat(huffman_code[node->symbol], path); // concatenate
            continue;
        }

        if (node->child[CHILD_RIGHT]) {
            vector_bit *path_cpy = vector_bit_dup(path);
            vector_void_ptr_push_back(gc, path_cpy);

            lifo_pair_push(open, (pair_t){node->child[CHILD_RIGHT], path_cpy}); // aggiungi il nodo alla pila con il relativo percorso fatto per raggiungerlo
            vector_bit_push(path_cpy, CHILD_RIGHT);
        }


        if (node->child[CHILD_LEFT]) {
            vector_bit *path_cpy = vector_bit_dup(path);
            vector_void_ptr_push_back(gc, path_cpy);

            lifo_pair_push(open, (pair_t){node->child[CHILD_LEFT], path_cpy}); // aggiungi il nodo alla pila con il relativo percorso fatto per raggiungerlo
            vector_bit_push(path_cpy, CHILD_LEFT);
        }

    }

    return symbol_table;

}
