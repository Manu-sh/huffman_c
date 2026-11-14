#pragma once
#include <assert.h>
#include <histogram.h>
#include <stdlib.h>
#include <string.h>

#include <pqueue_huffman_node.h>
#include <vector_huffman_node.h>

#include <huffman_node.h>
#include <stdint.h>

bool lt(huffman_node_t *a, huffman_node_t *b) {
    return a->freq > b->freq;
}


typedef struct {
    vector_huffman_node *gc; // store huffman node somewhere in heap
    const huffman_node_t *root;
    uint32_t height;
} huffman_tree_t;


void huffman_tree_free(huffman_tree_t *self) {

    if (!(self->gc)) {
        free(self);
        return;
    }

    while (LIKELY(!vector_huffman_node_is_empty(self->gc)))
        huffman_node_free( vector_huffman_node_pop_back(self->gc) );

    vector_huffman_node_free(self->gc);

    //#ifndef NDEBUG
        memset(self, 0, sizeof(*self)); // set every member to 0 before free
    //#endif

    free(self);
}

huffman_tree_t * huffman_tree_new(const histogram_t *histogram) {


    huffman_tree_t *self = calloc(1, sizeof(huffman_tree_t));

    if (!(self->gc = vector_huffman_node_new())) {
        free(self);
        return NULL;
    }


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


    for (uint_fast16_t symbol = 0; symbol < 256; symbol++) {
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
