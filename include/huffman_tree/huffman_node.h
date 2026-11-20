#pragma once

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

#include <utils.h>

enum { CHILD_LEFT, CHILD_RIGHT, CHILD_LEN };

typedef struct huffman_node_t huffman_node_t;
struct huffman_node_t {
    uint64_t freq;
    uint8_t symbol;
    huffman_node_t *child[CHILD_LEN];
};

static FORCED(inline) huffman_node_t * huffman_node_new() {
    return calloc(1, sizeof(huffman_node_t));
}

static FORCED(inline) huffman_node_t * huffman_node_new_leaf(uint8_t symbol, uint64_t frequency) {

    huffman_node_t *self = calloc(1, sizeof(huffman_node_t));
    if (!self) die("todo");

    self->freq   = frequency;
    self->symbol = symbol;

    return self;
}


static FORCED(inline) huffman_node_t * huffman_node_new_subtree(huffman_node_t *left, huffman_node_t *right) {

    assert(left && right);

    huffman_node_t *self = calloc(1, sizeof(huffman_node_t));
    if (!self) die("todo");


    if (left->freq >= UINT32_MAX || right->freq >= UINT32_MAX)
        die("overflow detected");

    if (left->freq+right->freq >= UINT32_MAX)
        die("overflow detected");

    self->child[CHILD_LEFT]  = left;
    self->child[CHILD_RIGHT] = right;
    self->freq = left->freq + right->freq; // F = n1.freq + n2.freq

    return self;
}


static FORCED(inline) bool huffman_node_is_leaf(const huffman_node_t *self) {
    return self->child[CHILD_LEFT] == self->child[CHILD_RIGHT]; // nullptr == nullptr
}


static FORCED(inline) void huffman_node_free(huffman_node_t *self) {
    free(self);
}
