#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include <vector_bit/vector_bit.h>
#include <symbol_table/symbol_table.h>
#include <huffman_code/huffman_code.h>
#include <utils.h>

#include <stdio.h>
#include <assert.h>
#include <stdint.h>

#include <endian.h>

typedef struct __attribute__((packed)) {
    uint8_t magic[4];
    uint8_t reserved[16];
    uint32_t symbol_table_length; // length in bytes of symbol table 32 bit unsigned integer in little endian
} hafe_header_t;

static uint32_t hafe_calc_symbol_table_disk_size(const symbol_table_t *st) {

    uint32_t bsize = 0;
    for (unsigned sym = 0; sym < HUFFMAN_CODE_MAX_SYMBOLS; ++sym) {
        const huffman_code_t *hc = st->huffman_code[sym];
        if (huffman_code_is_empty(hc)) continue;

        bsize += sizeof(uint8_t); // symbol
        bsize += sizeof(uint8_t); // length -> space for len(huffman_code) which is <= 255
        bsize += vector_bit_effective_byte_size(hc); // space for bitstream
    }

    return bsize;
}


static bool write_entry(FILE *file, uint8_t sym, const huffman_code_t *hc) {

    uint8_t byte_length = vector_bit_effective_byte_size(hc);
    uint8_t bit_length = huffman_code_length(hc);

    bool ret;

    ret = fputc(sym, file) != EOF;                                                   // symbol
    ret = ret && (fwrite(&bit_length, sizeof(uint8_t), 1, file) == sizeof(uint8_t)); // length(huffman_code)
    ret = ret && (fwrite(vector_bit_data(hc), byte_length, 1, file) == byte_length); // huffman_code

    return ret;
}

void hafe_write(FILE *file, const symbol_table_t *st, const vector_bit *encoded) {

    if (!st || !encoded)
        die("incomplete format, pls set symbol table and the encoded bitstream before calling hafe_write()");

    hafe_header_t h;
    memcpy(h.magic,    "\x4d\x61\x6e\x75",  4);
    memset(h.reserved, '\x1d',             16);
    h.symbol_table_length = htole32(hafe_calc_symbol_table_disk_size(st));

    if (fwrite(h.magic, sizeof h.magic, 1, file) != 1)
        die("error writing the magic number");

    if (fwrite(h.reserved, sizeof h.reserved, 1, file) != 1)
        die("error writing reserved bytes");

    if (fwrite(&h.symbol_table_length, sizeof h.symbol_table_length, 1, file) != 1)
        die("error writing the symbol table size");

    // write symbol table
    for (unsigned sym = 0; sym < HUFFMAN_CODE_MAX_SYMBOLS; ++sym) {
        const huffman_code_t *hc = st->huffman_code[sym];
        if (huffman_code_is_empty(hc)) continue;
        if (!write_entry(file, sym, hc))
            die("write_entry(): error writing the symbol table");
    }

    // write the bitstream size in bits
    const uint64_t bitstream_bitsz = htole64(vector_bit_length(encoded));
    if (fwrite(&bitstream_bitsz, sizeof bitstream_bitsz, 1, file) != 1)
        die("error writing the length in bits of bitstream");

    const uint64_t effective_byte_size = vector_bit_effective_byte_size(encoded);
    if (fwrite(vector_bit_data(encoded), effective_byte_size, 1, file) != 1)
        die("error writing the bitstream");

}


uint8_t * hafe_read(FILE *file) {

}
