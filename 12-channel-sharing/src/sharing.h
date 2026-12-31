#ifndef SHARING_H
#define SHARING_H
#include <stdint.h>

typedef enum { CC, CP, CR, PULSE } Mode;
typedef enum { EQUAL, WEIGHTED } Policy;
typedef struct {
    Mode mode;
    double demand, volts, limit_a[2];
    Policy policy;
    int32_t tick, start, end;
    double sample_a[2];
} Snapshot;
typedef enum {
    OK, BAD_INPUT, LOW_V, LOW_R, CAPACITY, PULSE_SAMPLE,
    REQUEST_LIMIT, SAMPLE_LIMIT, REQUEST_SUM, SAMPLE_SUM
} Status;
typedef struct {
    double total_a, ref_a[2];
    int channel;  /* 1 or 2 on a branch error */
} Allocation;

Status audit(Snapshot in, Allocation *out);
#endif
