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

        vector_u8 *data = stream_content(stdin);

        histogram_t *hst = histogram_new();
        histogram_calc(hst, vector_u8_data(data), vector_u8_length(data));

        huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
        symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);

        histogram_free(hst);
        huffman_tree_free(tree);

        vector_bit *encoded = mem_encode(
            vector_u8_data(data),
            vector_u8_length(data),
            symbol_table
        );

        vector_u8_free(data);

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
