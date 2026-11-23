#pragma once

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>


/*
 NOTE: to use inline you need to compile at least with c99, you can disable inline defining FORCED(_) as a macro that do nothing
 __STDC_VERSION__ is a macro defined with c95 (199409L)
*/

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 199901L
    #define FORCED(_)
#endif


/* just hope that is a real inline */
#ifndef FORCED
    #define FORCED(_UNUSED_) inline __attribute__((always_inline))
#endif

#define LIKELY(_EXP_)       __builtin_expect(_EXP_, 1)
#define UNLIKELY(_EXP_)     __builtin_expect(_EXP_, 0)

#define VLEN(_ARRAY_)((int)(sizeof((_ARRAY_)) / sizeof(*(_ARRAY_))))

void die(const char *msg) {
    fprintf(stderr, "%s\n", msg);
    exit(EXIT_FAILURE);
}


#define MIN(_A_,_B_) ( ((_A_) < (_B_)) ? (_A_) : (_B_) )


#define __helper static FORCED(inline)


static FORCED(inline) bool oswrite(FILE *file, const void *buf, size_t len) {
    return fwrite(buf, len, 1, file) == 1;
}

static FORCED(inline) bool osread(void *buf, size_t len, FILE *file) {
    return fread(buf, len, 1, file) == 1;
}
