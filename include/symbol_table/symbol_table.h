#pragma once
#include "vector_bit/vector_bit.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <utils.h>

#include <huffman_code/huffman_code.h>
#include <huffman_tree/huffman_node.h>
#include <huffman_tree/huffman_tree.h>
#include <symbol_table/open_nodes_stack.h>

// vector<bits>[256] -> map[sym] = huffman_code
typedef struct {
    huffman_code_t *huffman_code[256];
} symbol_table_t;

// a private function that should not be called directly
static symbol_table_t * _symbol_table_new() {

    symbol_table_t *self = malloc(sizeof(symbol_table_t));

    if (UNLIKELY(!self))
        return NULL;

    for (int_fast16_t i = 0; i < VLEN(self->huffman_code); ++i) {
        self->huffman_code[i] = huffman_code_new();

        if (UNLIKELY(!self->huffman_code[i])) {
            while (--i >= 0) huffman_code_free(self->huffman_code[i]);
            free(self);
            return NULL;
        }
    }

    return self;
}


static huffman_code_t * symbol_table_longest(const symbol_table_t *self) {

    huffman_code_t *hc_max = self->huffman_code[0];
    uint_fast64_t hc_len = huffman_code_length(hc_max);

    for (int_fast16_t i = 1; i < VLEN(self->huffman_code); ++i) {
        huffman_code_t *c = self->huffman_code[i];
        const uint_fast64_t l = huffman_code_length(c);
        if (l <= hc_len) continue;
        hc_max = c;
        hc_len = l;
    }

    return hc_max;
}

static void symbol_table_free(symbol_table_t *self) {

    if (!self) return;

    for (int_fast16_t i = 0; i < VLEN(self->huffman_code); ++i) {
        // printf("vector_bit_free(%p)\n", (void *)self->huffman_code[i]);
        huffman_code_free(self->huffman_code[i]);
        self->huffman_code[i] = NULL;
    }

    free(self);
}

static FORCED(inline) huffman_code_t * symbol_table_get(const symbol_table_t *restrict self, uint8_t symbol) {
    return self->huffman_code[symbol];
}

static symbol_table_t * symbol_table_from_huffman_tree(const huffman_tree_t *tree) {

    symbol_table_t *self = _symbol_table_new();
    huffman_code_t **huffman_code = self->huffman_code;

    const huffman_node_t *root = tree->root;
    assert(!huffman_node_is_leaf(root));

    lifo_pair *open = lifo_pair_new(); // a stack<node, path_to_reach_that_node>

    for (lifo_pair_push(open, (pair_t){root, huffman_code_new()}); !lifo_pair_is_empty(open);) {

        pair_t pair_node_path = lifo_pair_pop(open);

        const huffman_node_t *node = pair_node_path.node;
        huffman_path_t       *path = pair_node_path.path; // path is a list of edges in binary (left=0, right=1)

        if (huffman_node_is_leaf(node)) {
            huffman_path_merge(huffman_code[node->symbol], path); // concatenate
            huffman_path_free(path);
            continue;
        }

        if (node->child[CHILD_RIGHT]) {
            huffman_code_t *path_right_child = huffman_code_dup(path);
            huffman_path_add_step(path_right_child, CHILD_RIGHT);
            lifo_pair_push(open, (pair_t){node->child[CHILD_RIGHT], path_right_child}); // aggiungi il nodo alla pila con il relativo percorso fatto per raggiungerlo
        }

        if (node->child[CHILD_LEFT]) {
            huffman_code_t *path_left_child = huffman_code_dup(path);
            huffman_path_add_step(path_left_child, CHILD_LEFT);
            lifo_pair_push(open, (pair_t){node->child[CHILD_LEFT], path_left_child}); // aggiungi il nodo alla pila con il relativo percorso fatto per raggiungerlo
        }

        // printf("->> huffman_path_free(%p)\n", (void *)path);
        huffman_path_free(path); // free the visited path
    }

    lifo_pair_free(open);
    return self;
}


// you can use the huffman_tree * that this function return ONLY for decode() operations
static huffman_tree_t * symbol_table_to_huffman_tree(const symbol_table_t *self) {

    huffman_node_t *root = huffman_node_new();
    huffman_tree_t *tree = huffman_tree_new(root);
    if (!tree) {
        huffman_node_free(root);
        return NULL;
    }

    for (uint_fast16_t symbol = 0; symbol < VLEN(self->huffman_code); ++symbol) {

        const huffman_path_t *const path = self->huffman_code[symbol];
        if (huffman_path_is_invalid(path))
            continue;

        // mkpath() TODO: FUZZY TEST
        huffman_node_t *cur_node = tree->root;
        for (uint16_t i = 0; i < huffman_path_length(path); ++i) {

            const bool direction = huffman_path_access(path, i); // CHILD_LEFT=0, CHILD_RIGHT=1

            // follow the direction if the node already exist
            if (cur_node->child[direction]) {
                cur_node = cur_node->child[direction];
                continue;
            }

            // otherwise place a new node
            cur_node = cur_node->child[direction] = huffman_node_new_leaf('\0', 0);
        }

        // at the end of the loop cur_node is pointing to the root or another leaf, every leaf has the symbol
        assert(cur_node);
        assert(huffman_node_is_leaf(cur_node));

        cur_node->symbol = symbol;
        cur_node->freq   = 1; // a dummy value, we don't have any information about the frequencies stored in the original treee
    }

    return tree;
}
