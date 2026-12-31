#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include <stdio.h>

typedef struct {
    int32_t start_s, end_s;
    int16_t target_a, feedback_a, voltage_v, sent;
} Interval;

extern const Interval square[4];
int audit(const Interval *rows, size_t count, FILE *out);

#endif
