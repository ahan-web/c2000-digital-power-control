#ifndef CAPTURE_H
#define CAPTURE_H

#include <stddef.h>
#include <stdint.h>

enum Claim { OBSERVE, QUIET, FROZEN, PAIR };
typedef struct {
    uint32_t slot, foreground, timer, serial, pwm;
    unsigned event, display, read_a, read_b;
    enum Claim claim;
} Capture;

enum Issue {
    INCOMPLETE = 1, INVALID_BIT = 2, EVENT_PRESENT = 4,
    ADVANCED = 8, BAD_PAIR = 16, UNKNOWN_CLAIM = 32
};

typedef struct {
    uint32_t display, unseen, split, a, b;  /* Bit i represents slot i. */
    unsigned issues;
} Evidence;

extern const Capture normal[9];
Evidence inspect(const Capture *rows, size_t count);

#endif
