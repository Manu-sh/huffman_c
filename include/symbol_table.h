#pragma once

#include "huffman_tree.h"
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

#include <vector_bit/vector_bit.h>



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

        if (UNLIKE(!self->huffman_code[i])) {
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

void symbol_table_from_huffman_tree(huffman_tree_t *tree) {

    const huffman_node_t *root = tree->root;


    // std::forward_list<pair<const HuffmanNode *, HuffmanCode>> open; // a stack


}
