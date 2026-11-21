#include "huffman_code/huffman_code.h"
#include "vector_bit/bitutils.h"
#include <asm-generic/errno-base.h>
#include <histogram.h>
#include <huffman_tree/huffman_tree.h>
#include <symbol_table/symbol_table.h>
#include <vector_bit/vector_bit.h>
#include <vector_u8.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fast_lookup/fast_lookup.h>

vector_bit * encode(const char *s) {

    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);

    vector_bit *ret = vector_bit_new();
    vector_bit_resize(ret, strlen(s)*8);

    for (const uint8_t *ch = (uint8_t *)s; *ch; ++ch) {
        printf("%c -> ", *ch);
        const vector_bit *tmp = symbol_table_get(symbol_table, *ch);
        char str_buffer[HUFFMAN_CODE_MAX_LENGTH + 1]; // +1 if for the string terminator '\0'
        printf("%s\n", vector_bit_to_cstr(tmp, str_buffer, sizeof str_buffer));
        vector_bit_cat(ret, tmp);
    }

    symbol_table_free(symbol_table);
    huffman_tree_free(tree);
    histogram_free(hst);

    return ret;
}

vector_u8 * decode(const huffman_tree_t *tree, const vector_bit *encoded) {

    const uint64_t len = vector_bit_length(encoded);
    vector_u8 *decoded = vector_u8_new();

    uint8_t symbol;
    for (uint64_t steps = 0, i = 0; i < len; i += steps) {
        steps = decode_next_symbol(tree, encoded,  i, &symbol);
        //printf("tree -> decoded sym: %c, steps: %zu\n", symbol, steps);
        vector_u8_push_back(decoded, symbol);
    }

    return decoded;
}

vector_u8 * decode2(const huffman_tree_t *tree, fast_lookup_t *fl, const vector_bit *encoded) {


    const uint8_t CHUNK_SIZE = 8;
    const uint64_t len = vector_bit_length(encoded);
    vector_u8 *decoded = vector_u8_new();

    if (len < CHUNK_SIZE) assert(0); // todo goto normal decode;

    uint8_t symbol;
    uint64_t sym_blen;
    int shm = 0;

    // TODO: decodificare poi gli ultimi len-CHUNK_SIZE bit normalmente

    for (uint64_t bit_idx = 0; bit_idx < len - CHUNK_SIZE;) {

        uint8_t chunk = encoded->v[bit_idx / 8];
        chunk <<= shm;

        uint8_t byte = take_few_bits(chunk, fl->kbits);
        printf("chunk -> %08b\n", chunk);
        printf("key -> %08b\n", byte);
        printf("bit_i -> %zu\n", bit_idx);

        if (fast_lookup_get(fl, byte, &symbol, &sym_blen)) {
            //printf("here -> [%c, %zu]\n", symbol, sym_blen);
            vector_u8_push_back(decoded, symbol);
            bit_idx += sym_blen;
            shm += sym_blen;
            shm %= CHUNK_SIZE;
            continue;
        }

        uint64_t steps = decode_next_symbol(tree, encoded, bit_idx, &symbol);
        assert(steps);
        vector_u8_push_back(decoded, symbol);
        bit_idx += steps;
        shm = 0;
    }

    return decoded;
}

int main() {

    const char *s = "hello world";
    vector_bit *encoded = encode(s);

    char *dst = malloc( vector_bit_length(encoded) + 1 );
    vector_bit_to_cstr(encoded, dst, vector_bit_length(encoded) + 1);
    printf("huffmancode: %s\n", dst);

    // XX
    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);


    fast_lookup_t *fl = fast_lookup_new( 8 );
    fast_lookup_populate(fl, symbol_table);

    #if 0
    fast_lookup_set(fl, symbol_table_get(symbol_table, 'l'), 'l');
    fast_lookup_set(fl, symbol_table_get(symbol_table, 'h'), 'h');

    uint8_t symbol;
    uint64_t sym_blen;
    assert(fast_lookup_get(fl, 0b0100, &symbol, &sym_blen) );
    printf("here -> [%c, %zu]\n", symbol, sym_blen);
    assert(fast_lookup_get(fl, 0b1000, &symbol, &sym_blen) );
    printf("here -> [%c, %zu]\n", symbol, sym_blen);
    #endif

    vector_u8 *decoded = decode2(tree, fl, encoded);
    printf("decoded: \"%.*s\"\n", vector_u8_length(decoded), vector_u8_data(decoded));
    vector_u8_free(decoded);

    symbol_table_free(symbol_table);
    huffman_tree_free(tree);
    histogram_free(hst);

    // TODO: fast_lookup_free(fl);

    vector_bit_free(encoded);
    free(dst);
}

#if 0
int main() {

    //const char *s = "h";
    //const char *s = "hh";
    const char *s = "hello world";
    vector_bit *encoded = encode(s);
    char *dst = malloc( vector_bit_length(encoded) + 1 );
    vector_bit_to_cstr(encoded, dst, vector_bit_length(encoded) + 1);

    printf("huffmancode: %s\n", dst);

    // XX
    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);
    huffman_tree_t *tree_clone   = symbol_table_to_huffman_tree(symbol_table);

    vector_u8 *decoded_orig = decode(tree, encoded);
    vector_u8 *decoded = decode(tree_clone, encoded);

    printf("%.*s\n", vector_u8_length(decoded_orig), vector_u8_data(decoded_orig));
    printf("%.*s\n", vector_u8_length(decoded), vector_u8_data(decoded));

    vector_u8_free(decoded);
    vector_u8_free(decoded_orig);

    symbol_table_free(symbol_table);
    assert(tree->root != tree_clone->root);

    huffman_tree_free(tree_clone);
    huffman_tree_free(tree);
    histogram_free(hst);
    // XX

    vector_bit_free(encoded);
    free(dst);
    return 0;
}
#endif
