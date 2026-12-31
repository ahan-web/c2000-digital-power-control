#ifndef BUCK_H
#define BUCK_H
#include <stdint.h>

typedef struct {
    int32_t input_mv, duty_per_mille, target_mv;
} Point;

typedef struct {
    int64_t output_uv, error_uv;
    enum { INVALID, OUTSIDE, PASS } verdict;
} Result;

Result check(Point point);
#endif
