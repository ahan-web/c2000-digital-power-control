#ifndef TICKS_H
#define TICKS_H
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

enum { SLOTS = 12, PERIOD_US = 12 };
typedef struct { int32_t slot; char channel; int32_t us; } Update;
typedef struct {
    int32_t times[SLOTS / 2];
    int count, bad_gaps;
    int64_t max_us;
    double mean_us;
} Cadence;
typedef struct {
    Cadence channel[2];
    bool missing[SLOTS];
    size_t invalid, offsets;
} Audit;

Audit audit(const Update *rows, size_t length);
bool passed(const Audit *result);
#endif
