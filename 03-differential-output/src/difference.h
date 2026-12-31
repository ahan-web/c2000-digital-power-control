#ifndef DIFFERENCE_H
#define DIFFERENCE_H
#include <stdint.h>
#include <stdbool.h>

typedef enum { ZERO, CHARGE, DISCHARGE } Direction;
typedef struct {
    int32_t bus_mv, a_per_mille, b_per_mille, emf_mv;
    int32_t resistance_mohm, inductance_mh, initial_ma;
    Direction prediction;
} Circuit;

/* Start each group at {0} and retain its first valid voltage. */
typedef struct { bool seen; int64_t delta_uv; } Group;
enum { DRIFT = 1, WRONG_DIRECTION = 2, INVALID = 4 };
typedef struct {
    int64_t delta_uv;
    double steady_a, slope_a_s;
    Direction actual;
    unsigned issues;
} Evaluation;

Evaluation evaluate(Circuit c, Group *group);
#endif
