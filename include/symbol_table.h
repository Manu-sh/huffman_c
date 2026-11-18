#pragma once
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <utils.h>

#include <gc/gc.h>


// TODO: SPOSTARE STA ROBA IN HUFFMAN_CODE.H
#define MAX_SYMBOLS 256 // a byte can store 256 different symbols
#define VECTOR_BIT_DEFAULT_BIT_CAPACITY MAX_SYMBOLS
#include <vector_bit/vector_bit.h>

// i prefix-free-code sono lunghi al massimo 256-1
// the maximum length of prefix free codes, is 255.
// the reason is that every prefix free code (length in bits) never exceed the
// (number of symbols in the alphabet - 1) = 255 bits

#define  HUFFMAN_CODE_MAX_LENGTH (MAX_SYMBOLS - 1)

//    vector_bit *huffman_code[MAX_SYMBOLS]; -> incapsulare in huffman_code



#include <huffman_tree/huffman_node.h>
#include <huffman_tree/huffman_tree.h>
#include "dfs_open_nodes_stack.h"

// vector<bits>[256] -> map[sym] = huffman_code
typedef struct {
    gc_t *to_free;
    vector_bit *huffman_code[MAX_SYMBOLS];
} symbol_table_t;


// helper macro used easier garbage collection: GC(vector_bit_new())
#define GC(_P_)(gc_add(self->to_free, _P_, gc_cast(vector_bit_free)))


// a private function that should not be called directly
static symbol_table_t * _symbol_table_new() {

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
        // printf("vector_bit_free(%p)\n", (void *)self->huffman_code[i]);
        vector_bit_free(self->huffman_code[i]);
        self->huffman_code[i] = NULL;
    }

    gc_free(self->to_free);
    free(self);
}


symbol_table_t * symbol_table_from_huffman_tree(const huffman_tree_t *tree) {


    const huffman_node_t *root = tree->root;

    symbol_table_t *self = _symbol_table_new();
    vector_bit **huffman_code = self->huffman_code;

    if (huffman_node_is_leaf(root)) {
        vector_bit_push(huffman_code[root->symbol], CHILD_LEFT);
        return self;
    }


    lifo_pair *open = lifo_pair_new(); // a stack

    for (lifo_pair_push(open, (pair_t){root, GC(vector_bit_new())}); !lifo_pair_is_empty(open);) {

        pair_t pair_node_path = lifo_pair_pop(open); // path is a list of edges in binary (left=0, right=1)
        const huffman_node_t *node = pair_node_path.node;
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


#undef GC



huffman_tree_t * symbol_table_to_huffman_tree(const symbol_table_t *self) {

    huffman_tree_t *tree = _huffman_tree_new();
    if (!tree) return NULL;

    vector_huffman_node_push_back(
        tree->gc,
        tree->root = huffman_node_new_leaf('\0', 0)
    );

    for (uint_fast16_t symbol = 0; symbol < MAX_SYMBOLS; ++symbol) {

        const vector_bit *const path = self->huffman_code[symbol];
        if (vector_bit_is_empty(path) || vector_bit_length(path) > HUFFMAN_CODE_MAX_LENGTH)
            continue;

        // TODO: FUZZY TEST
        // mkpath
        huffman_node_t *cur_node = tree->root;
        for (uint64_t i = 0; i < vector_bit_length(path); ++i) {
            const bool direction = vector_bit_access(path, i); // CHILD_LEFT=0, CHILD_RIGHT=1

            if (cur_node->child[direction]) {
                cur_node = cur_node->child[direction]; // follow the direction if the node already exist
                continue;
            }

            cur_node = cur_node->child[direction] = huffman_node_new_leaf('\0', 0);
            vector_huffman_node_push_back(tree->gc, cur_node);
        }

        assert(cur_node);
        cur_node->symbol = symbol;
        cur_node->freq   = 1;
        assert(huffman_node_is_leaf(cur_node));
    }

    return tree;
}
