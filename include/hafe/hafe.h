/*
 * All integers are Little Endian.
 * Size is in bytes unless "var".
 *
 * +--------+------+-------------+------------+--------------------------------+
 * | Offset | Size | Name        | Example    | Description                    |
 * +--------+------+-------------+------------+--------------------------------+
 * | 0      | 4    | magic       | 4D616E75   | magic number                   |
 * | 4      | 16   | reserved    | 1D x16     | reserved bytes                 |
 * | 20     | 4    | symtab_len  | 3C000000   | symtab len bytes, u32 LE       |
 * | 24     | var  | symbol_tbl  | -          | see symbol table on disk       |
 * | var    | 8    | bs_len      | -          | bitstream len bits, u64 LE     |
 * | var    | var  | bitstream   | -          | compressed bitstream           |
 * +--------+------+-------------+------------+--------------------------------+
 *
 * bs_len excludes padding bits, if any.
 *
 * symbol_tbl is a contiguous sequence of variable-size entries.
 * Each entry describes one symbol and its prefix code.
 * Empty entries are not allowed.
 *
 * +--------+------+------------------------------------------+
 * | Offset | Size | Field                                    |
 * +--------+------+------------------------------------------+
 * | 0      | 1    | symbol (uint8_t)                         |
 * | 1      | 1    | prefix code length in bits, >0 (uint8_t) |
 * | 2      | var  | prefix code, ceil(len/8) bytes, >=1 byte |
 * +--------+------+------------------------------------------+
 *
 * The length field is in bits, excludes padding, and cannot be 0.
 *
 * Example: symbol 'c' with 3-bit prefix code 101:
 *   write 1 byte 'c', 1 byte 3, 1 byte 101xxxxx.
 *   Reader reads ceil(bits/8.0) bytes and uses only the first 3 bits.
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <vector_bit/vector_bit.h>
#include <symbol_table/symbol_table.h>
#include <huffman_code/huffman_code.h>
#include <utils.h>

#include <stdio.h>
#include <assert.h>
#include <stdint.h>

#include <endian.h>


typedef struct {
    symbol_table_t *st;
    vector_bit *encoded;
} hafe_distil_t;

void hafe_distil_free(hafe_distil_t *self) {
    symbol_table_free(self->st);
    vector_bit_free(self->encoded);
}


typedef struct __attribute__((packed)) {
    uint8_t magic[4];
    uint8_t reserved[16];
    uint32_t symbol_table_bsize; // length in bytes of symbol table 32 bit unsigned integer in little endian
} hafe_header_t;


__helper uint32_t hafe_calc_symbol_table_disk_size(const symbol_table_t *st) {

    uint32_t bsize = 0;
    for (unsigned sym = 0; sym < HUFFMAN_CODE_MAX_SYMBOLS; ++sym) { // for each valid huffman code

        const huffman_code_t *hc = st->huffman_code[sym];

        if (huffman_code_is_empty(hc)) continue;

        assert(!huffman_code_is_invalid(hc));
        // | symbol  | bit_length(code) | prefix code |

        bsize += sizeof(uint8_t); // symbol
        bsize += sizeof(uint8_t); // length -> space for len(huffman_code) which is <= 255
        bsize += vector_bit_effective_byte_size(hc); // space for bitstream
    }

    return bsize;
}


// see symbol table on disk
__helper bool write_entry(FILE *file, uint8_t sym, const huffman_code_t *hc) {

    uint8_t byte_length = vector_bit_effective_byte_size(hc);
    uint8_t bit_length = huffman_code_length(hc);

    bool ret;

    ret = fputc(sym, file) != EOF;                                // symbol
    ret = ret && oswrite(file, &bit_length, sizeof(uint8_t));     // length(huffman_code)
    ret = ret && oswrite(file, vector_bit_data(hc), byte_length); // huffman_code

    return ret;
}


// return 0 on failure otherwise the bytes read
__helper size_t read_next_entry(symbol_table_t *st, FILE *file) {

    size_t bread = 0;

    uint8_t sym;        // symbol
    uint8_t bit_length; // bitstream length in bits without padding


    if (!osread(&sym, sizeof(uint8_t), file))
        return 0;

    bread += sizeof(uint8_t);


    if (!osread(&bit_length, sizeof(uint8_t), file))
        return 0;

    bread += sizeof(uint8_t);



    // we need this to know at which byte stop reading the bit-stream
    uint8_t byte_length = bytes_required(bit_length);
    if (byte_length == 0)
        die("refuse to create a symbol table entry with size 0");

    if (byte_length > 32) // max length for huffmancodes is 255 bit (32 byte)
        die("invalid huffman code length");

    uint8_t tmp[32];
    if (!osread(tmp, byte_length, file))
        return 0;

    huffman_code_t *hc = vector_bit_make_from_mem(tmp, bit_length);
    if (!hc) return 0;

    // STORE the readed huffman code into symbol_table_t *st
    vector_bit_mov(st->huffman_code[sym], hc);
    vector_bit_free(hc);


    return bread += byte_length;
}


void hafe_write(FILE *file, const symbol_table_t *st, const vector_bit *encoded) {

    if (!st || !encoded)
        die("incomplete format, pls set symbol table and the encoded bitstream before calling hafe_write()");

    hafe_header_t h;
    memcpy(h.magic,    "\x4d\x61\x6e\x75",  4);
    memset(h.reserved, '\x1d',             16);
    h.symbol_table_bsize = htole32(hafe_calc_symbol_table_disk_size(st));

    if (!oswrite(file, h.magic, sizeof h.magic))
        die("error writing the magic number");

    if (!oswrite(file, h.reserved, sizeof h.reserved))
        die("error writing reserved bytes");

    if (!oswrite(file, &h.symbol_table_bsize, sizeof h.symbol_table_bsize))
        die("error writing the symbol table size");

    // write symbol table
    for (uint_fast16_t sym = 0; sym < HUFFMAN_CODE_MAX_SYMBOLS; ++sym) {
        const huffman_code_t *hc = st->huffman_code[sym];
        if (huffman_code_is_empty(hc)) continue;
        if (!write_entry(file, sym, hc))
            die("write_entry(): error writing the symbol table");
    }

    // write the compressed bitstream size in bits
    const uint64_t bitstream_bitsz = htole64(vector_bit_length(encoded));
    if (!oswrite(file, &bitstream_bitsz, sizeof bitstream_bitsz))
        die("error writing the length in bits of bitstream");

    const uint64_t effective_byte_size = vector_bit_effective_byte_size(encoded);
    if (!oswrite(file, vector_bit_data(encoded), effective_byte_size))
        die("error writing the bitstream");

}



// | symbol  | bit_length(code) | prefix code |
static symbol_table_t * hafe_read_symbol_table(FILE *file, uint32_t symbol_table_bsize) {

    symbol_table_t *st = _symbol_table_new();
    for (uint64_t byte_read = 0; byte_read != symbol_table_bsize;) { // i don't like much do-while
        if (!(byte_read += read_next_entry(st, file)))
            die("ooops read symbol table entry");
    }

    return st;
}


hafe_distil_t hafe_read(FILE *file) {

    hafe_header_t h;

    // read magic
    if (!osread(h.magic, 4, file) || memcmp(h.magic, "\x4d\x61\x6e\x75", 4))
        die("missing or invalid magic number");

     // read and ignore reserved bytes
    if (!osread(h.reserved, 16, file))
        die("missing reserved bytes");

    // read symbol_table length
    if (!osread(&h.symbol_table_bsize, sizeof h.symbol_table_bsize, file))
        die("missing symbol table length");

    h.symbol_table_bsize = le32toh(h.symbol_table_bsize); // convert to host order

    // read symbol table
    symbol_table_t *st = hafe_read_symbol_table(file, h.symbol_table_bsize);


    uint64_t bitstream_bitsz;
    // read bitstream size in bits
    if (!osread(&bitstream_bitsz, sizeof bitstream_bitsz, file)) {
        symbol_table_free(st);
        die("missing bitstream size in bits");
    }

    bitstream_bitsz = le64toh(bitstream_bitsz);

    // finally read the bitstream
    vector_bit *bit_stream = vector_bit_new();

    //vector_bit_resize(bit_stream, bitstream_bitsz + 1); // +1 because we move bit_idx manually and its required that v[bit_idx] point to the next empty bit
    vector_bit_expand_of(bit_stream, bitstream_bitsz);

    // read the bitstream
    if (!osread(vector_bit_data(bit_stream), bytes_required(bitstream_bitsz), file)) {
        symbol_table_free(st);
        vector_bit_free(bit_stream);
        die("incomplete bitstream");
    }

    // TODO: this is bad
    assert(bit_stream->bit_capacity > bitstream_bitsz);
    bit_stream->bit_idx = bitstream_bitsz;

    return (hafe_distil_t) {
        .st = st,
        .encoded = bit_stream,
    };

}
