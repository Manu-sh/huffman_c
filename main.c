#include <stddef.h>
#define _DEFAULT_SOURCE // required to enable htole32() macro


#include <histogram.h>
#include <huffman_tree/huffman_tree.h>
#include <symbol_table/symbol_table.h>
#include <vector_bit/vector_bit.h>
#include <vector_u8.h>

#include <hafe/hafe.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

vector_bit * encode(const char *s, uint64_t len) {

    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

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

    FILE *file = fopen("test.hafe", "w+");
    assert(file);
    hafe_write(file, symbol_table, encoded);
    fclose(file);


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


#if 0
int main(int argc, char *argv[]) {

    assert(argc > 1);


    FILE *file = fopen(argv[1], "r");
    assert(file);

    hafe_distil_t distil = hafe_read(file);
    fclose(file);

    huffman_tree_t *tree_clone = symbol_table_to_huffman_tree(distil.st);
    vector_u8 *decoded = decode(tree_clone, distil.encoded);

    assert(vector_bit_length(distil.encoded));

    //printf("%.*s\n", vector_u8_length(decoded), vector_u8_data(decoded));

    fwrite(vector_u8_data(decoded), vector_u8_length(decoded), 1, stdout);

    huffman_tree_free(tree_clone);
    vector_u8_free(decoded);
    hafe_distil_free(&distil);
}
#endif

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
    vector_u8 *decoded = decode(tree_clone, huf.encoded);

    fwrite(vector_u8_data(decoded), vector_u8_length(decoded), 1, stdout);

    huffman_tree_free(tree_clone);
    vector_u8_free(decoded);
    hafe_distil_free(&huf);
}
