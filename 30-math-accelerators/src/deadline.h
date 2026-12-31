#ifndef DEADLINE_H
#define DEADLINE_H

#include <stddef.h>
#include <stdint.h>

/* Values are in units of 10^-7. INT32_MIN marks a nonfinite result. */
typedef struct {
    uint32_t tick;
    int32_t reference, candidate;
    int32_t base_ticks, trial_ticks, budget;
} Sample;

enum Issue {
    INVALID_INPUT = 1, ORDER = 2, NONFINITE = 4, ERROR_LIMIT = 8,
    BRANCH = 16, BASE_TIME = 32, TRIAL_TIME = 64
};

typedef struct {
    unsigned issues;
    uint32_t first_bad_tick;
    int64_t min_slack, max_error;
    double mean_base, mean_trial;
} Review;

extern const Sample normal[4];
Review review(const Sample *samples, size_t count);

#endif
