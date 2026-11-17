#pragma once
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <utils.h>

#include <gc.h>

#define MAX_SYMBOLS 256 // a byte can store 256 different symbols

#define VECTOR_BIT_DEFAULT_BIT_CAPACITY MAX_SYMBOLS
#include <vector_bit/vector_bit.h>

#include "huffman_node.h"
#include "huffman_tree.h"

// vector<bits>[256] -> map[sym] = huffman_code
typedef struct {
    gc_t *to_free;
    vector_bit *huffman_code[MAX_SYMBOLS];
} symbol_table_t;


symbol_table_t * symbol_table_new() {

    symbol_table_t *self = malloc(sizeof(symbol_table_t));

    if (UNLIKELY(!self))
        return NULL;

    if (!(self->to_free = gc_new())) {
        free(self);
        return NULL;
    }

    for (int_fast16_t i = 0; i < MAX_SYMBOLS; ++i) {
        self->huffman_code[i] = vector_bit_new();

        if (UNLIKELY(!self->huffman_code[i])) {
            while (--i >= 0) vector_bit_free(self->huffman_code[i]);
            gc_free(self->to_free);
            free(self);
            return NULL;
        }
    }

    return self;
}


void symbol_table_free(symbol_table_t *self) {

    for (int_fast16_t i = 0; i < MAX_SYMBOLS; ++i) {
        printf("vector_bit_free(%p)\n", self->huffman_code[i]);
        vector_bit_free(self->huffman_code[i]);
        self->huffman_code[i] = NULL;
    }

    gc_free(self->to_free);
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
#include <details/generics/gslinked_list/glifo.c>

#undef TYPENAME
#undef TYPEID


symbol_table_t * symbol_table_from_huffman_tree(huffman_tree_t *tree) {


    huffman_node_t *root = tree->root;

    symbol_table_t *self = symbol_table_new();
    vector_bit **huffman_code = self->huffman_code;

    if (huffman_node_is_leaf(root)) {
        vector_bit_push(huffman_code[root->symbol], CHILD_LEFT);
        return self;
    }


    // TODO: questa roba è il male
    lifo_pair *open = lifo_pair_new(); // a stack

    #define GC(_P_)(gc_add(self->to_free, _P_, gc_cast(vector_bit_free)))

    for (lifo_pair_push(open, (pair_t){root, GC(vector_bit_new())}); !lifo_pair_is_empty(open);) {

        pair_t pair_node_path = lifo_pair_pop(open); // path is a list of edges in binary (left=0, right=1)
        huffman_node_t *node = pair_node_path.node;
        vector_bit     *path = pair_node_path.path;

        if (huffman_node_is_leaf(node)) {
            vector_bit_cat(huffman_code[node->symbol], path); // concatenate
            continue;
        }

        if (node->child[CHILD_RIGHT]) {
            vector_bit *path_cpy = GC(vector_bit_dup(path));
            lifo_pair_push(open, (pair_t){node->child[CHILD_RIGHT], path_cpy}); // aggiungi il nodo alla pila con il relativo percorso fatto per raggiungerlo
            vector_bit_push(path_cpy, CHILD_RIGHT);
        }


        if (node->child[CHILD_LEFT]) {
            vector_bit *path_cpy = GC(vector_bit_dup(path));
            lifo_pair_push(open, (pair_t){node->child[CHILD_LEFT], path_cpy}); // aggiungi il nodo alla pila con il relativo percorso fatto per raggiungerlo
            vector_bit_push(path_cpy, CHILD_LEFT);
        }

    }

    lifo_pair_free(open);

    return self;
}
