#pragma once

#include "utils.h"
#include <stdint.h>
#include <stdlib.h>

#include <utils.h>

typedef struct {
    uint64_t frequency[256]; // K=symbols .es 'a', 'b'...
} histogram_t;


histogram_t * histogram_new() {
    return calloc(1, sizeof(histogram_t));
}

void histogram_calc(histogram_t *self, const uint8_t *data, uint64_t len) {

      if (UNLIKELY(UINT64_MAX == len))
          die("overflow, invalid length value");

      for (uint64_t i = 0; i < len; ++i)
          ++self->frequency[ data[i] ];
}

FORCED(inline) uint64_t histogram_get(histogram_t *self, const uint8_t symbol) {
    return self->frequency[symbol];
}

void histogram_free(histogram_t *self) {
    free(self);
}
