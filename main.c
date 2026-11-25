#define _DEFAULT_SOURCE // required to enable htole32() macro

#include <stddef.h>

#include <histogram.h>
#include <huffman_tree/huffman_tree.h>
#include <symbol_table/symbol_table.h>
#include <vector_bit/vector_bit.h>
#include <vector_u8.h>

#include <hafe/hafe.h>
#include <huffman.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[]) {

    enum  {
        COMPRESS = 1,
        DECOMPRESS
    };

    int mode = argc > 1 ? DECOMPRESS : COMPRESS;

    if (mode == COMPRESS) { // compress a binary file

        vector_u8 *str = stream_content(stdin);

        uint8_t *s = vector_u8_data(str);
        uint64_t len = vector_u8_length(str);

        histogram_t *hst = histogram_new();
        histogram_calc(hst, s, len);

        huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
        symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);

        histogram_free(hst); hst = 0;
        huffman_tree_free(tree);

        vector_bit *encoded = vector_bit_new();
        vector_bit_resize(encoded, vector_u8_length(str)*8);

        for (uint64_t i = 0; i < len; ++i) {
            const vector_bit *tmp = symbol_table_get(symbol_table, s[i]);
            vector_bit_cat(encoded, tmp);
        }

        vector_u8_free(str); len = 0; str = NULL;

        hafe_write(stdout, symbol_table, encoded);
        symbol_table_free(symbol_table);
        vector_bit_free(encoded);

        return 0;
    }

    hafe_distil_t huf = hafe_read(stdin);
    huffman_tree_t *tree_clone = symbol_table_to_huffman_tree(huf.st);
    vector_u8 *decoded = mem_decode(huf.encoded, tree_clone);

    fwrite(vector_u8_data(decoded), vector_u8_length(decoded), 1, stdout);

    huffman_tree_free(tree_clone);
    vector_u8_free(decoded);
    hafe_distil_free(&huf);
}
