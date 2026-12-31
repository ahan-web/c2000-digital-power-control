#ifndef CYCLE_H
#define CYCLE_H

#include <stdio.h>
#include <stdint.h>

typedef enum {
    HOST, RECEIVE, ADOPT, SAMPLE, REFERENCE, FAULT,
    EFFORT, LIMIT, WRITE, LOAD, REPORT, EVENT_COUNT
} Kind;

typedef enum { COMPLETE, NO_TICK, NO_CHANNEL, NO_GENERATION, NO_VALUE } Missing;

typedef struct {
    Kind kind;
    int32_t tick;
    char channel, generation;
    int32_t value;
    Missing missing;
} Event;

extern const Event normal[EVENT_COUNT];
int reconstruct(const Event *rows, size_t count, FILE *out);

#endif
