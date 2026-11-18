#pragma once
#include "utils.h"
#include "vector_bit/vector_bit.h"
#include <assert.h>
#include <histogram.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <huffman_tree/ds/pqueue_huffman_node.h>
#include <huffman_tree/ds/vector_huffman_node.h>
#include <huffman_tree/huffman_node.h>

#include <stdint.h>

#include <fifo/fifo_void_ptr.h>
#include <lifo/lifo_void_ptr.h>


typedef struct {
    vector_huffman_node *gc; // store huffman node somewhere in heap
    huffman_node_t *root;
} huffman_tree_t;


void dfs_free(huffman_tree_t *self) {

    fifo_void_ptr *open   = fifo_void_ptr_new(); // node to visit
    lifo_void_ptr *closed = lifo_void_ptr_new(); // visited node

    fifo_void_ptr_push(open, self->root);

    while (!fifo_void_ptr_is_empty(open)) { // TODO: sarebbe meglio un do-while ma mi fanno cagare

        huffman_node_t *cur_node = (huffman_node_t *)fifo_void_ptr_pop(open);
        lifo_void_ptr_push(closed, cur_node);

        /*
        printf("visiting the node(%p) [s:%c, f:%zu] {L: %p, R: %p}\n",
            (void *)cur_node, cur_node->symbol, cur_node->freq,
            (void *)cur_node->child[CHILD_LEFT],
            (void *)cur_node->child[CHILD_RIGHT]
        );
        */

        if (cur_node->child[CHILD_LEFT])
            fifo_void_ptr_push(open, cur_node->child[CHILD_LEFT]);

        if (cur_node->child[CHILD_RIGHT])
            fifo_void_ptr_push(open, cur_node->child[CHILD_RIGHT]);
    }

    fifo_void_ptr_free(open);

    while (!lifo_void_ptr_is_empty(closed)) {
        huffman_node_t *node = (huffman_node_t *)lifo_void_ptr_pop(closed);
        huffman_node_free(node);
    }

    lifo_void_ptr_free(closed);

}


bool lt(huffman_node_t *a, huffman_node_t *b) {
    return a->freq > b->freq;
}

// TODO: fixme se l'albero ha altezza 1 ovvero c'è solo 1 carattere la funzione non printa una ceppa
// in altre parole se la radice è una foglia allora siamo in un edge case da gestire a parte

uint64_t huffman_tree_path2symbol(const huffman_tree_t *self, const vector_bit *bit_stream,
    uint64_t from_index, uint8_t *symbol) {

    const uint64_t blen = vector_bit_length(bit_stream);
    assert(from_index < blen);

    huffman_node_t *cur_node = self->root;
    uint64_t bit_idx = from_index;

    while (cur_node && !huffman_node_is_leaf(cur_node)) {
        if (bit_idx >= blen) return 0;
        const bool direction = vector_bit_access(bit_stream, bit_idx); // CHILD_LEFT=0, CHILD_RIGHT=1
        cur_node = cur_node->child[direction];
        ++bit_idx;
    }

    assert(cur_node);
    *symbol = cur_node->symbol;
    return bit_idx - from_index + (cur_node == self->root);
}



huffman_tree_t * _huffman_tree_new() {

    huffman_tree_t *self = calloc(1, sizeof(huffman_tree_t));

    if (!(self->gc = vector_huffman_node_new())) {
        free(self);
        return NULL;
    }

    return self;
}

void huffman_tree_free(huffman_tree_t *self) {

    if (!(self->gc)) {
        free(self);
        return;
    }

    while (LIKELY(!vector_huffman_node_is_empty(self->gc))) {
        printf("huffman_node_free(%p)\n", (void *)vector_huffman_node_back(self->gc));
        huffman_node_free( vector_huffman_node_pop_back(self->gc) );
    }

    vector_huffman_node_free(self->gc);
    free(self);
}


huffman_tree_t * huffman_tree_new(const histogram_t *histogram) {

    huffman_tree_t *self = _huffman_tree_new();
    if (!self) return NULL;

    /*
    huffman(c)
        n = |c|
        q = c
        for i = 1 to n - 1
            allocate a new node z
            z.left  = x = extract_min(q)
            z.right = y = extract_min(q)
            z.freq  = x.freq + y.freq
            insert(q, z)
        return extract_min(q) // return the root tree
    */

    for (uint_fast16_t symbol = 0; symbol < VLEN(histogram->frequency); symbol++) {
        if (histogram->frequency[symbol] == 0) continue;
        vector_huffman_node_push_back(self->gc, huffman_node_new_leaf(symbol, histogram->frequency[symbol]));
    }

    pqueue_huffman_node *pq = pqueue_huffman_node_new(lt);

    for (int i = 0, len = vector_huffman_node_length(self->gc); i < len; i++)
        pqueue_huffman_node_add(pq, vector_huffman_node_access(self->gc, i) );


    while (LIKELY(pqueue_huffman_node_length(pq) > 1)) {

        huffman_node_t *x = pqueue_huffman_node_remove(pq);
        if (UNLIKELY(pqueue_huffman_node_is_empty(pq)))
            break;

        huffman_node_t *y = pqueue_huffman_node_remove(pq);
        huffman_node_t *z = huffman_node_new_subtree(x, y);
        assert(z);

        vector_huffman_node_push_back(self->gc, z);
        pqueue_huffman_node_add(pq, z);
    }

    self->root = pqueue_huffman_node_peek(pq);
    pqueue_huffman_node_free(pq);

    return self;
}
