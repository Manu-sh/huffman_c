#include <histogram.h>
#include <huffman_tree/huffman_tree.h>
#include <symbol_table/symbol_table.h>
#include <vector_bit/vector_bit.h>
#include <vector_u8.h>
#include <utils.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


vector_bit * mem_encode(const char *s, uint64_t len, const symbol_table_t *st) {

    vector_bit *ret = vector_bit_new();
    vector_bit_resize(ret, len * 8);

    for (uint64_t i = 0; i < len; ++i) {
        const char *ch = s + i;
        // printf("%c -> ", *ch);
        const vector_bit *tmp = symbol_table_get(st, *ch);
        // char str_buffer[HUFFMAN_CODE_MAX_LENGTH + 1]; // +1 if for the string terminator '\0'
        // printf("%s\n", vector_bit_to_cstr(tmp, str_buffer, sizeof str_buffer));
        vector_bit_cat(ret, tmp);
    }

    return ret;
}



vector_bit * encode(const char *s, uint64_t len) {

    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, len);

    huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);

    vector_bit *ret = vector_bit_new();
    vector_bit_resize(ret, len*8);

    for (uint64_t i = 0; i < len; ++i) {
        const char *ch = s + i;
        // printf("%c -> ", *ch);
        const vector_bit *tmp = symbol_table_get(symbol_table, *ch);
        // char str_buffer[HUFFMAN_CODE_MAX_LENGTH + 1]; // +1 if for the string terminator '\0'
        // printf("%s\n", vector_bit_to_cstr(tmp, str_buffer, sizeof str_buffer));
        vector_bit_cat(ret, tmp);
    }

    symbol_table_free(symbol_table);
    huffman_tree_free(tree);
    histogram_free(hst);

    return ret;
}

vector_u8 * mem_decode(const huffman_tree_t *tree, const vector_bit *encoded) {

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

vector_u8 * stream_content(FILE *file) {

    vector_u8 *str = vector_u8_new();
    uint8_t buf[4096];

    vector_u8_resize(str, sizeof(buf) * 2);

    while (!feof(stdin)) {
        size_t nitems = fread(buf, sizeof(*buf), VLEN(buf), file);
        vector_u8_push_back_all(str, buf, nitems * sizeof(*buf));
    }

    return str;
}
