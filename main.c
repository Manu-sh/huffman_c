#include "histogram.h"
#include "huffman_tree.h"
#include "symbol_table.h"
#include "vector_bit/vector_bit.h"
#include <stdint.h>
#include <stdio.h>
#include <gc.h>
#include <string.h>

vector_bit * encode(const char *s) {

    histogram_t *hst = frequency_new();
    frequency_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_new(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);

    vector_bit *ret = vector_bit_new();
    vector_bit_resize(ret, strlen(s)*8);

    for (const char *p = s; *p; ++p) {
        //printf("%c -> ", *p);
        const vector_bit *tmp = symbol_table->huffman_code[*p];
        //char str_buffer[257];
        //printf("%s\n", vector_bit_to_cstr(tmp, str_buffer, sizeof str_buffer));
        vector_bit_cat(ret, tmp);
    }

    //printf("totali: %d\n", vector_gc_entries_length(garbage_collector.entries));

    symbol_table_free(symbol_table); // TODO: rimuovere o cambiare il GC
    huffman_tree_free(tree);
    frequency_free(hst);

    return ret;
}


int main() {

    gc_init();


    const char *s = "hello world";
    vector_bit *v = encode(s);

    char *dst = malloc( vector_bit_length(v) + 1 );
    vector_bit_to_cstr(v, dst, vector_bit_length(v) + 1);

    printf("%s\n", dst);

    vector_bit_free(v);
    gc_deinit();
    return 0;
}
