#ifndef WINDOW_H
#define WINDOW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum Source { RECORD, DISPLAY };
typedef struct {
    uint32_t slot;
    unsigned sync, in_range;
    enum Source source;
    int32_t current, voltage, command, applied;
    unsigned trip, gate, halt;
    const char *final;  /* Borrowed string, valid throughout the call. */
    bool invalid_number;  /* Set if any numeric field could not be decoded. */
} Record;

enum Hit { NONE = 0, CURRENT = 1, VOLTAGE = 2, TIE = 3, UNKNOWN = 4 };
typedef struct {
    enum Hit hit;
    uint32_t slot;  /* Meaningful only for CURRENT, VOLTAGE or TIE. */
    const char *problem;
} Finding;

extern const Record normal[2][4];
Finding first(const Record *window, size_t count);

#endif
