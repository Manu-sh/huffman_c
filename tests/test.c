#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <huffman.h>
#include <vector_bit/vector_bit.h>

#ifndef REQUIRE
    #define REQUIRE(_EXP_) (assert(_EXP_));
#endif

static void test_huffman_string() {

    {
        /*
            h -> 010
            e -> 011
            l -> 10
            l -> 10
            o -> 00
              -> 1100
            w -> 1101
            o -> 00
            r -> 1110
            l -> 10
            d -> 1111
            -> 01001110100011001101001110101111
        */

        const char *s = "hello world";
        vector_bit *encoded = encode(s, strlen(s) + 1);
        char buf[257];
        memset(buf, 0x1d, sizeof buf);

        {
            vector_bit_to_cstr(encoded, buf, sizeof buf);
            //printf("%s\n", buf);
            REQUIRE(strcmp(buf, "01001110100011001101001110101111") == 0);
        }

        // TODO: here
        //decode(tree, encoded)
        vector_bit_free(encoded);
    }

}


int main() {

    test_huffman_string();

}
