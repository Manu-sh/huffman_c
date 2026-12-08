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


vector_bit * mem_encode(const uint8_t *s, uint64_t len, const symbol_table_t *st) {

    vector_bit *ret = vector_bit_new();
    vector_bit_resize(ret, len * 8);

    for (uint64_t i = 0; i < len; ++i) {
        const uint8_t *ch = s + i;
        // printf("%c -> ", *ch);
        const vector_bit *const tmp = symbol_table_get(st, *ch);
        // char str_buffer[HUFFMAN_CODE_MAX_LENGTH + 1]; // +1 if for the string terminator '\0'
        // printf("%s\n", vector_bit_to_cstr(tmp, str_buffer, sizeof str_buffer));
        vector_bit_cat(ret, tmp);
    }

    return ret;
}

// huffman_tree *tree = do_we_have_original_tree_from_encoding ? original_tree : symbol_table_to_huffman_tree(symbol_table);
// mem_decode(encoded, tree);
vector_u8 * mem_decode(const vector_bit *encoded, const huffman_tree_t *tree) {

    const uint64_t len = vector_bit_length(encoded);
    vector_u8 *decoded = vector_u8_new();

    uint8_t symbol;
    for (uint64_t steps = 0; steps < len;) {
        steps += decode_next_symbol(tree, encoded,  steps, &symbol); // TODO(?) the retval could be zero and could lead an infinite loop
        // printf("tree -> decoded sym: %c, steps: %zu\n", symbol, steps);
        vector_u8_push_back(decoded, symbol);
    }

    return decoded;
}


vector_bit * encode(const uint8_t *s, uint64_t len) {

    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, len);

    huffman_tree_t *tree = huffman_tree_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);
    huffman_tree_free(tree);

    vector_bit *ret = mem_encode(s, len, symbol_table);

    symbol_table_free(symbol_table);
    histogram_free(hst);

    return ret;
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
