#ifndef DECODE_H
#define DECODE_H

#include <stdint.h>
#include <stddef.h>

enum fault { CLEAN, TRUNCATE, SHIFT, SWAP, OFFSET };
enum error { OK, LENGTH_OR_WIDTH, STATUS, PADDING, INVALID_MODE };
struct decoded {
    enum error error;
    int32_t count; /* Valid only on OK. */
};
/* The caller supplies length elements. Wide input preserves invalid values. */
struct decoded decode(const int32_t *words, size_t length, enum fault fault);

#endif
