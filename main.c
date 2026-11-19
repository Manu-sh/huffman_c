#include "histogram.h"
#include <huffman_tree/huffman_tree.h>
#include "symbol_table.h"
#include "vector_bit/vector_bit.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <gc.h>
#include <string.h>

vector_bit * encode(const char *s) {

    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);

    vector_bit *ret = vector_bit_new();
    vector_bit_resize(ret, strlen(s)*8);

    for (const uint8_t *p = (uint8_t *)s; *p; ++p) {
        //printf("%c -> ", *p);
        const vector_bit *tmp = symbol_table->huffman_code[*p];
        //char str_buffer[257];
        //printf("%s\n", vector_bit_to_cstr(tmp, str_buffer, sizeof str_buffer));
        vector_bit_cat(ret, tmp);
    }

    //printf("totali: %d\n", vector_gc_entries_length(garbage_collector.entries));

    symbol_table_free(symbol_table); // TODO: rimuovere o cambiare il GC
    huffman_tree_free(tree);
    histogram_free(hst);

    return ret;
}


char * decode(const huffman_tree_t *tree, const vector_bit *encoded) {

    // finchè non è una foglia (ovvero contiene un simbolo) prendi il prossimo bit

}



#if 0
int main() {

    //const char *s = "h";
    //const char *s = "hh";
    const char *s = "hello world";
    vector_bit *v = encode(s);
    char *dst = malloc( vector_bit_length(v) + 1 );
    vector_bit_to_cstr(v, dst, vector_bit_length(v) + 1);

    // XX
    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_new(hst);

    // TODO: SE C'È 1 SOLO SIMBOLO SBARELLA
    for (uint64_t i = 0; i < vector_bit_length(v);) {
        uint8_t symbol;
        //printf("from: %zu\n", i);
        uint64_t steps = huffman_tree_path2symbol(tree, v,  i, &symbol);
        printf("decoded sym: %c, steps: %zu\n", symbol, steps);
        i += steps;
    }

    printf("len: %zu\n", vector_bit_length(v));
    huffman_tree_free(tree);
    histogram_free(hst);
    // XX

    vector_bit_free(v);
    free(dst);
    return 0;
}
#endif

int main() {

    //const char *s = "hh";
    //const char *s = "hh";
    const char *s = "hello world";
    vector_bit *v = encode(s);
    char *dst = malloc( vector_bit_length(v) + 1 );
    vector_bit_to_cstr(v, dst, vector_bit_length(v) + 1);

    // XX
    histogram_t *hst = histogram_new();
    histogram_calc(hst, (uint8_t *)s, strlen(s));

    huffman_tree_t *tree = huffman_tree_make_from_histogram(hst);
    symbol_table_t *symbol_table = symbol_table_from_huffman_tree(tree);





    huffman_tree_t *tree_clone = symbol_table_to_huffman_tree(symbol_table);


    // TODO: SE C'È 1 SOLO SIMBOLO SBARELLA
    for (uint64_t i = 0; i < vector_bit_length(v);) {
        uint8_t symbol;
        //printf("from: %zu\n", i);
        uint64_t steps = huffman_tree_path2symbol(tree_clone, v,  i, &symbol);
        printf("decoded sym: %c, steps: %zu\n", symbol, steps);
        i += steps;
    }

    printf("len: %zu\n", vector_bit_length(v));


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
