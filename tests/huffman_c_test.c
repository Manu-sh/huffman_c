#define  _DEFAULT_SOURCE

#include <histogram.h>
#include <huffman_tree/huffman_tree.h>
#include <stdint.h>
#include <symbol_table/symbol_table.h>
#include <vector_u8.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <huffman.h>
#include <vector_bit/vector_bit.h>

#ifndef REQUIRE
    #define REQUIRE(_EXP_) (assert(_EXP_));
#endif

static void test_huffman_string_hello_world() {

    {
        /*
            h -> 010
            e -> 011
            l -> 10
            l -> 10
            o -> 00
              -> 1100
            w -> 1101
            o -> 00
            r -> 1110
            l -> 10
            d -> 1111
            -> 01001110100011001101001110101111
        */

        const char *s = "hello world";
        size_t slen = strlen(s);

        histogram_t *hst = histogram_new();
        histogram_calc(hst, (uint8_t *)s, slen);
        huffman_tree_t *tree = huffman_tree_from_histogram(hst);
        symbol_table_t *st   = symbol_table_from_huffman_tree(tree);

        vector_bit *encoded = mem_encode((uint8_t *)s, slen, st);

        {
            char buf[257];
            memset(buf, 0x1d, sizeof buf);
            vector_bit_to_cstr(encoded, buf, sizeof buf);
            REQUIRE(strcmp(buf, "01001110100011001101001110101111") == 0);
        }

        // TODO: here
        vector_u8 *decoded = mem_decode(encoded, tree);

        REQUIRE(vector_u8_length(decoded) == slen);
        REQUIRE(memcmp(vector_u8_data(decoded), "hello world", strlen("hello world")) == 0);

        histogram_free(hst);
        huffman_tree_free(tree);
        symbol_table_free(st);
        vector_bit_free(encoded);
        vector_u8_free(decoded);
    }

}

static void try_decode(const char *s) {

    size_t slen = strlen(s);

    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, slen);
    huffman_tree_t *tree = huffman_tree_from_histogram(hst);
    symbol_table_t *st   = symbol_table_from_huffman_tree(tree);

    vector_bit *encoded = mem_encode((uint8_t *)s, slen, st);
    vector_u8 *decoded = mem_decode(encoded, tree);

    REQUIRE(vector_u8_length(decoded) == slen);
    REQUIRE(memcmp(vector_u8_data(decoded), s, slen) == 0);

    histogram_free(hst);
    huffman_tree_free(tree);
    symbol_table_free(st);
    vector_bit_free(encoded);
    vector_u8_free(decoded);
}

static void test_huffman_strings() {

    try_decode("il mio angolo di cielo e un triangolo di pelo");
    try_decode("aaaaabbbbbbbbbccccccccccccdddddddddddddeeeeeeeeeeeeeeeefffffffffffffffffffffffffffffffffffffffffffff");
    try_decode("\x1dmiao miao miao miaooo");
    try_decode("BPPRRRRRRBPGRGPR");
    try_decode("abccdddeeeeeffffffffggggggggggggghhhhhhhhhhhhhhhhhhhhh");
    try_decode("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaabbbbbbbbbbbbbccccccccccccddddddddddddddddddddddddeeeeeeeeefffff");

}


int main() {

    test_huffman_string_hello_world();
    test_huffman_strings();

}
