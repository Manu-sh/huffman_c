#pragma once
#include <stdio.h>

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>

#include <utils.h>
#include <histogram.h>

#include <huffman_tree/ds/pqueue_huffman_node.h>
#include <huffman_tree/huffman_node.h>
#include <vector_bit/vector_bit.h>
#include <fifo/fifo_void_ptr.h>

typedef struct {
    huffman_node_t *root;
} huffman_tree_t;


bool lt(huffman_node_t *a, huffman_node_t *b) {
    return a->freq > b->freq;
}


// uint64_t steps = decode_next_symbol(huffman_tree, vbit, vbit_idx, &symbol)
// The return value step is a size, not and index
static uint64_t decode_next_symbol(const huffman_tree_t *self,
    const vector_bit *encoded,
    uint64_t from_index, uint8_t *symbol) {

    const uint64_t blen = vector_bit_length(encoded);
    huffman_node_t *cur_node = self->root;
    uint64_t bit_idx;

    if (from_index >= blen || !cur_node)
        return 0;

    for (bit_idx = from_index; bit_idx < blen; ++bit_idx) {

        if (huffman_node_is_leaf(cur_node)) { // symbol decoded
            *symbol = cur_node->symbol;
            return bit_idx - from_index;
        }

        const bool direction = vector_bit_access(encoded, bit_idx); // CHILD_LEFT=0, CHILD_RIGHT=1
        if (!(cur_node = cur_node->child[direction]))
            return 0; // invalid path/tree
    }

    *symbol = cur_node->symbol;
    return bit_idx - from_index;
}


// an empty huffman tree
static FORCED(inline) huffman_tree_t * huffman_tree_new(huffman_node_t *root) {

    huffman_tree_t *self = calloc(1, sizeof(huffman_tree_t));
    if (!self) return NULL;

    self->root = root;
    return self;
}

static FORCED(inline) void huffman_tree_free(huffman_tree_t *self) {

    if (!self) return;

    if (!self->root) {
        free(self);
        return;
    }

    // pre-order visit
    fifo_void_ptr *open = fifo_void_ptr_new(); // node to visit
    fifo_void_ptr_push(open, self->root);

    while (!fifo_void_ptr_is_empty(open)) { // TODO: sarebbe meglio un do-while ma mi fanno cagare

        huffman_node_t *cur_node = (huffman_node_t *)fifo_void_ptr_pop(open);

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

        printf("visiting the node(%p) [s:%c, f:%zu]\n",
            (void *)cur_node, cur_node->symbol, cur_node->freq
        );

        huffman_node_free(cur_node); // free the visited node
    }

    fifo_void_ptr_free(open);
    self->root = NULL;

    free(self);
}


static huffman_tree_t * huffman_tree_make_from_histogram(const histogram_t *histogram) {

    huffman_tree_t *self = huffman_tree_new(NULL);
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

    pqueue_huffman_node *pq = pqueue_huffman_node_new(lt);
    for (uint_fast16_t symbol = 0; symbol < VLEN(histogram->frequency); symbol++) {
        if (histogram->frequency[symbol] == 0) continue;
        pqueue_huffman_node_add(pq, huffman_node_new_leaf(symbol, histogram->frequency[symbol])); // TODO: ex. GC
    }

    while (LIKELY(pqueue_huffman_node_length(pq) > 1)) {

        huffman_node_t *x = pqueue_huffman_node_remove(pq);
        if (UNLIKELY(pqueue_huffman_node_is_empty(pq)))
            break;

        huffman_node_t *y = pqueue_huffman_node_remove(pq);
        huffman_node_t *z = huffman_node_new_subtree(x, y); // TODO: ex. GC
        assert(z);

        pqueue_huffman_node_add(pq, z);
    }

    self->root = pqueue_huffman_node_peek(pq);
    pqueue_huffman_node_free(pq);

    // TODO: workaround
    // se la radice è una foglia ciò significa che potrebbe contenere un simbolo (oppure nessuno)
    // se contiene un simbolo fai in modo che l'huffmancode sia 0 e sposta tale simbolo come figlio
    // nel suo nodo root->child[0]
    if (huffman_node_is_leaf(self->root) && self->root->freq > 0) {
        self->root->child[CHILD_LEFT] = huffman_node_new_leaf(self->root->symbol, self->root->freq); // assign an arbitrary huffman_code: 0
        self->root->symbol = self->root->freq = 0;
    }

    return self;
}

/*
#define huffman_tree_new(T) _Generic((T), \
    const histogram_t * : huffman_tree_from_histogram(T), \
          histogram_t * : huffman_tree_from_histogram(T), \
          default : _huffman_tree_new() \
)
*/
