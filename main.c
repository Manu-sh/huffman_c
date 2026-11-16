#include "histogram.h"
#include "huffman_tree.h"
#include "symbol_table.h"
#include "vector_bit/vector_bit.h"
#include <stdint.h>
#include <stdio.h>
#include <gc.h>
#include <string.h>

int main() {

    gc_init();


    const char *s = "hello world";

    histogram_t *hst = frequency_new();
    frequency_calc(hst, (uint8_t *)s, strlen(s));


    huffman_tree_t *tree = huffman_tree_new(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);


    for (const char *p = s; *p; ++p) {

        printf("%c -> ", *p);
        const vector_bit *tmp = symbol_table->huffman_code[*p];
        for (int i = 0; i < vector_bit_length(tmp); ++i)
            printf("%c", vector_bit_access(tmp, i) ? '1' : '0');

        puts("");
    }

    printf("totali: %d\n", vector_gc_entries_length(garbage_collector.entries));


    symbol_table_free(symbol_table);
    huffman_tree_free(tree);
    frequency_free(hst);

    gc_deinit();
    return 0;
}
