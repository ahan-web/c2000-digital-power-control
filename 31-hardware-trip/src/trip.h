#ifndef TRIP_H
#define TRIP_H

#include <stdint.h>

enum Mode { CBC, OST };
typedef struct {
    enum Mode mode;
    int16_t start, end, isr, boundary, review;
    unsigned wired, active_high, force_low;
} Route;

typedef struct {
    int32_t first, last;  /* Inclusive slots, -1 if absent. */
} Span;

typedef struct {
    Span low, flag;
    const char *problem;
} Trace;

extern const Route routes[2];
Trace replay(Route route);

#endif
