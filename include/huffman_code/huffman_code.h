#pragma once

#include <stdint.h>
#include <assert.h>
#include <stdbool.h>

#include <utils.h>

#define HUFFMAN_CODE_MAX_SYMBOLS 256 // a byte can store 256 different symbols

// i prefix-free-code sono lunghi al massimo 256-1
// the maximum length of prefix free codes, is 255.
// the reason is that every prefix free code (length in bits) never exceed the
// (number of symbols in the alphabet - 1) = 255 bits
#define HUFFMAN_CODE_MAX_LENGTH (HUFFMAN_CODE_MAX_SYMBOLS - 1)

//#define VECTOR_BIT_DEFAULT_BIT_CAPACITY HUFFMAN_CODE_MAX_SYMBOLS
#include <vector_bit/vector_bit.h>

typedef vector_bit huffman_path_t;
typedef vector_bit huffman_code_t;

#define huffman_code_new() (vector_bit_new())
#define huffman_code_is_empty(_SELF_)(vector_bit_is_empty(_SELF_))
#define huffman_code_length(_SELF_)(vector_bit_length(_SELF_))
#define huffman_code_dup(_SELF_)(vector_bit_dup(_SELF_))
#define huffman_code_access(_SELF_, _BIT_INDEX_)(vector_bit_access(_SELF_, _BIT_INDEX_))
#define huffman_code_free(_SELF_)(vector_bit_free(_SELF_))

#define huffman_path_new() (huffman_code_new())
#define huffman_path_is_empty(_SELF_)(huffman_code_is_empty(_SELF_))
#define huffman_path_length(_SELF_)(huffman_code_length(_SELF_))
#define huffman_path_dup(_SELF_)(huffman_code_dup(_SELF_))
#define huffman_path_add_step(_SELF_, _DIRECTION_)(vector_bit_push(_SELF_, _DIRECTION_))
#define huffman_path_access(_SELF_, _BIT_INDEX_)(huffman_code_access(_SELF_, _BIT_INDEX_))
#define huffman_path_free(_SELF_)(huffman_code_free(_SELF_))


static FORCED(inline) bool huffman_code_is_invalid(const huffman_code_t *self) {
    return huffman_code_is_empty(self) || huffman_code_length(self) > HUFFMAN_CODE_MAX_LENGTH;
}

static FORCED(inline) void huffman_path_merge(huffman_path_t *self, const huffman_path_t *other) {

    if ((huffman_code_length(self) + huffman_code_length(other)) > HUFFMAN_CODE_MAX_LENGTH) {
        assert(0);
        return;
    }

    vector_bit_cat(self, other); // concatenate
}


#define huffman_path_is_invalid(_SELF_)(huffman_code_is_invalid(_SELF_))

// #undef VECTOR_BIT_DEFAULT_BIT_CAPACITY
