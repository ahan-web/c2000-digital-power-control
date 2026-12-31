#ifndef CALIBRATE_H
#define CALIBRATE_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

enum { MAX_KNOTS = 4 };
typedef struct { uint16_t counts[2]; int32_t ma; } Anchor;
typedef struct { double code, amps; } Point;
typedef struct {
    const char *unit;
    Anchor low, high;
    size_t count;
    Point residual[MAX_KNOTS];
} Table;
typedef struct {
    double left, right, slope, zero;
    size_t count;
    Point residual[MAX_KNOTS];
} Record;

/* Only successful fits produce conversion records in amperes. */
const char *fit(const Table *table, Record *out);
bool convert(const Record *record, double code, double *amps);
bool round_trip(const Record *record, Record *out);
bool within(double error_a);
#endif
