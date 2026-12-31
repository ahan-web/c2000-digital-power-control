#ifndef TIMELINE_H
#define TIMELINE_H
#include <stddef.h>
#include <stdint.h>

typedef enum { TRIGGER, HOLD, READY, ENTRY, READ, WRITE, LOAD, EDGE, COUNT } Event;
typedef struct { Event event; int32_t tick; } Stamp;
enum { EARLY = 1, LATE = 2, INVALID = 4 };

typedef struct {
    Event order[COUNT];
    int64_t slack, margin;
    unsigned issues;
} Timing;

Timing inspect(const Stamp *rows, size_t length);
#endif
