#pragma once
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <utils.h>

#include <gc/gc.h>

#include <huffman_code/huffman_code.h>
#include <huffman_tree/huffman_node.h>
#include <huffman_tree/huffman_tree.h>
#include "dfs_open_nodes_stack.h"

// vector<bits>[256] -> map[sym] = huffman_code
typedef struct {
    gc_t *to_free;
    huffman_code_t *huffman_code[256];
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

    for (int_fast16_t i = 0; i < VLEN(self->huffman_code); ++i) {
        self->huffman_code[i] = huffman_code_new();

        if (UNLIKELY(!self->huffman_code[i])) {
            while (--i >= 0) huffman_code_free(self->huffman_code[i]);
            gc_free(self->to_free);
            free(self);
            return NULL;
        }
    }

    return self;
}


void symbol_table_free(symbol_table_t *self) {

    for (int_fast16_t i = 0; i < VLEN(self->huffman_code); ++i) {
        // printf("vector_bit_free(%p)\n", (void *)self->huffman_code[i]);
        huffman_code_free(self->huffman_code[i]);
        self->huffman_code[i] = NULL;
    }

    gc_free(self->to_free);
    free(self);
}


symbol_table_t * symbol_table_from_huffman_tree(const huffman_tree_t *tree) {


    const huffman_node_t *root = tree->root;

    symbol_table_t *self = _symbol_table_new();
    huffman_code_t **huffman_code = self->huffman_code;

    if (huffman_node_is_leaf(root)) {
        huffman_path_add_step(huffman_code[root->symbol], CHILD_LEFT);
        return self;
    }


    lifo_pair *open = lifo_pair_new(); // a stack<node, path_to_reach_that_node>

    for (lifo_pair_push(open, (pair_t){root, GC(huffman_code_new())}); !lifo_pair_is_empty(open);) {

        pair_t pair_node_path = lifo_pair_pop(open); // path is a list of edges in binary (left=0, right=1)
        const huffman_node_t *node = pair_node_path.node;
        huffman_path_t       *path = pair_node_path.path;

        if (huffman_node_is_leaf(node)) {
            huffman_path_merge(huffman_code[node->symbol], path); // concatenate
            continue;
        }

        if (node->child[CHILD_RIGHT]) {
            huffman_code_t *path_cpy = GC(huffman_code_dup(path));
            lifo_pair_push(open, (pair_t){node->child[CHILD_RIGHT], path_cpy}); // aggiungi il nodo alla pila con il relativo percorso fatto per raggiungerlo
            huffman_path_add_step(path_cpy, CHILD_RIGHT);
        }

        if (node->child[CHILD_LEFT]) {
            huffman_code_t *path_cpy = GC(huffman_code_dup(path));
            lifo_pair_push(open, (pair_t){node->child[CHILD_LEFT], path_cpy}); // aggiungi il nodo alla pila con il relativo percorso fatto per raggiungerlo
            huffman_path_add_step(path_cpy, CHILD_LEFT);
        }

    }

    lifo_pair_free(open);
    return self;
}


#undef GC


// TODO: QUESTO DEVE STARE IN HUFFAN_TREE.H?
huffman_tree_t * symbol_table_to_huffman_tree(const symbol_table_t *self) {

    huffman_tree_t *tree = _huffman_tree_new();
    if (!tree) return NULL;

    tree->root = huffman_node_new_leaf('\0', 0);

   //vector_huffman_node_push_back(tree->gc, tree->root); // GC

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
            //vector_huffman_node_push_back(tree->gc, cur_node); // GC
        }

        // at the end of the loop cur_node is pointing to the root or another leaf, every leaf has the symbol
        assert(cur_node);
        assert(huffman_node_is_leaf(cur_node));

        cur_node->symbol = symbol;
        cur_node->freq   = 1; // a dummy value, we don't have any information about the frequencies stored in the original treee
    }

    return tree;
}
