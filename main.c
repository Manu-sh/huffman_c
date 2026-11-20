#include <histogram.h>
#include <huffman_tree/huffman_tree.h>
#include <stdlib.h>
#include <symbol_table/symbol_table.h>
#include <vector_bit/vector_bit.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

vector_bit * encode(const char *s) {

    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);

    vector_bit *ret = vector_bit_new();
    vector_bit_resize(ret, strlen(s)*8);

    for (const uint8_t *p = (uint8_t *)s; *p; ++p) {
        printf("%c -> ", *p);
        const vector_bit *tmp = symbol_table->huffman_code[*p];
        char str_buffer[257];
        printf("%s\n", vector_bit_to_cstr(tmp, str_buffer, sizeof str_buffer));
        vector_bit_cat(ret, tmp);
    }

    //printf("totali: %d\n", vector_gc_entries_length(garbage_collector.entries));

    symbol_table_free(symbol_table); // TODO: rimuovere o cambiare il GC
    huffman_tree_free(tree);
    histogram_free(hst);

    return ret;
}


int main() {

    //const char *s = "h";
    //const char *s = "hh";
    const char *s = "hello world";
    vector_bit *v = encode(s);
    char *dst = malloc( vector_bit_length(v) + 1 );
    vector_bit_to_cstr(v, dst, vector_bit_length(v) + 1);

    printf("huffmancode: %s\n", dst);

    // XX
    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);





    huffman_tree_t *tree_clone = symbol_table_to_huffman_tree(symbol_table);


    for (uint64_t i = 0; i < vector_bit_length(v);) {

        /*
        uint8_t test_sym;
        uint64_t test_step = decode_next_symbol(tree, v,  vector_bit_length(v) + 1, &test_sym);
        printf("test_step: %zu", test_step);
        exit(0);
        */

        uint8_t symbol;
        //printf("from: %zu\n", i);
        uint64_t steps = decode_next_symbol(tree, v,  i, &symbol);
        printf("tree -> decoded sym: %c, steps: %zu\n", symbol, steps);
        i += steps;
    }
    printf("tree -> len: %zu\n", vector_bit_length(v));

    for (uint64_t i = 0; i < vector_bit_length(v);) {
        uint8_t symbol;
        //printf("from: %zu\n", i);
        uint64_t steps = decode_next_symbol(tree_clone, v,  i, &symbol);
        printf("tree clone -> decoded sym: %c, steps: %zu\n", symbol, steps);
        i += steps;
    }
    printf("tree clone -> len: %zu\n", vector_bit_length(v));


    symbol_table_free(symbol_table);

    assert(tree->root != tree_clone->root);

    huffman_tree_free(tree_clone);
    huffman_tree_free(tree);
    histogram_free(hst);
    // XX

    vector_bit_free(v);
    free(dst);
    return 0;
}
