#pragma once
#include "huffman_code/huffman_code.h"
#include "symbol_table/symbol_table.h"
#include "vector_bit/bitutils.h"
#include "vector_bit/vector_bit.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


static FORCED(inline) uint64_t take_few_bits_u64(uint64_t d64, uint8_t bit_length) {
    assert(bit_length < 64 && bit_length > 0);
    return d64 >> (64 - bit_length);
}

// https://stackoverflow.com/questions/13804629/huffman-code-with-lookup-table
// https://stackoverflow.com/questions/2235208/how-to-decode-huffman-code-quickly

/*
    o  -> 00     ℓ=2   v=00₂=0   → indici 0000..0011 (4 entry)  → (o,2)
    l  -> 10     ℓ=2   v=10₂=2   → indici 1000..1011 (4 entry)  → (l,2)
    h  -> 010    ℓ=3   v=010₂=2  → indici 0100,0101  (2 entry)  → (h,3)
    e  -> 011    ℓ=3   v=011₂=3  → indici 0110,0111  (2 entry)  → (e,3)
    ␠  -> 1100   ℓ=4   v=1100₂=12 → indice 1100      (1 entry)  → (␠,4)
    w  -> 1101   ℓ=4   v=1101₂=13 → indice 1101      (1 entry)  → (w,4)
    r  -> 1110   ℓ=4   v=1110₂=14 → indice 1110      (1 entry)  → (r,4)
    d  -> 1111   ℓ=4   v=1111₂=15 → indice 1111      (1 entry)  → (d,4)
*/


typedef struct {
    uint8_t symbol;
    uint8_t bit_length;
} fast_lookup_entry_t;

typedef struct {
    fast_lookup_entry_t *map;
    uint16_t map_length;
    uint16_t k;
} fast_lookup_t;

// k=max_code_length
static fast_lookup_t * fast_lookup_new(uint8_t k) {

    assert(k <= 8 && k > 1);

    fast_lookup_t *self = malloc(sizeof(fast_lookup_t));
    assert(self);

    self->k = k;
    self->map_length = 1 << k;
    self->map = malloc(self->map_length);
    assert(self->map);

    return self;
}

// per ogni simbolo crea tutte le sue entry
// TODO: usare assign_bit e access_bit su array a lunghezza fissa di massimo k bit

void __fast_lookup_set(const fast_lookup_t *self, const huffman_code_t *hcode, uint8_t symbol) {

    const uint8_t k = self->k;
    uint64_t l = huffman_code_length(hcode);

    assert(l <= k); // es. k=8

    uint8_t v = vector_bit_back_byte_without_padding(hcode);
    uint8_t start = v << (k - l);
    uint8_t end   = (v + 1) << (k - l);
/*
    printf("k=%hu\n", k);
    printf("l=%zu\n", l);
    printf("v=%hu\n", v);
*/
    for (uint_fast16_t idx = start; idx < end; ++idx) {
        assert(idx < self->map_length);
        //printf("map[%04b] = { '%c', %zu }\n", idx, symbol, l);
        self->map[idx] = (fast_lookup_entry_t) {
            .symbol     = symbol,
            .bit_length = l,
        };
    }

}

bool fast_lookup_get(fast_lookup_t *self, uint8_t chunk, uint8_t *symbol, uint64_t *sym_blen) {

    if (chunk > self->map_length)
        return false;

    // TODO: probabilmente si può rimuovere tutto
    //assert(self->k == 8);
    uint8_t key = chunk;
    if (key != chunk || key >= self->map_length)
        return false;

    const fast_lookup_entry_t *entry = self->map + key;
    *symbol   = entry->symbol;
    *sym_blen = entry->bit_length;

    return true;
}


void fast_lookup_populate(fast_lookup_t *self, const symbol_table_t *symbol_table) {

    // SHRINK DOWN K
    huffman_code_t *hc = symbol_table_longest(symbol_table);
    if (huffman_code_length(hc) < self->k)
        self->k = huffman_code_length(hc);

    for (uint_fast16_t i = 0; i < 256; ++i) {
        const huffman_code_t *hc = symbol_table->huffman_code[i];
        if (huffman_code_is_invalid(hc) || huffman_code_length(hc) > self->k)
            continue;

        __fast_lookup_set(self, hc, i);
    }

}
