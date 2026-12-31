#ifndef PAIRS_H
#define PAIRS_H
#include <stdint.h>
#include <stdbool.h>

enum { V, I, STREAMS, CAPACITY = 2 };
/* A zero channel denotes an absent entry. Time means acquisition or read time. */
typedef struct { char channel; uint32_t generation, us; } Tag;
typedef struct { Tag request, voltage, current; } Row;
typedef struct { Tag data[CAPACITY]; unsigned head, count; } Queue;
typedef struct {
    Queue fifo[STREAMS];
    bool published[2], requested;
    uint32_t last[2];
} Replay;
typedef enum {
    QUEUED, PUBLISH, STALLED, CHANNEL, REPEATED, GENERATION, AGE, SKEW, INVALID, FULL
} Verdict;
typedef struct {
    Verdict verdict;
    unsigned stream;
    uint32_t age[STREAMS], skew;
} Decision;

/* Start with a zeroed Replay. FULL and INVALID terminate the trace. */
Decision step(Replay *state, Row row);
bool drained(const Replay *state);
#endif
