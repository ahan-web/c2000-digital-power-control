#ifndef FILTER_H
#define FILTER_H
#include <stdbool.h>
#include <stddef.h>

enum { MAX_UPDATES = 8, NONE = -1 };
typedef struct {
    double amps;
    bool step, report_after;
    double expected_a;
} Update;
typedef struct {
    int reports;
    double low_pass, feedback, gain, sum;
} Reading;
typedef struct {
    Reading points[MAX_UPDATES];
    int step, crossing, expected_crossing, mismatch;
    bool valid;
} Trace;

Trace replay(const Update *rows, size_t count, bool cascade, bool fixed_gain);
bool passed(const Trace *trace);
#endif
