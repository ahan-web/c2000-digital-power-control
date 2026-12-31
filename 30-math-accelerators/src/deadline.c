#include "deadline.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

const Sample normal[4] = {
    {1, 2500000, 2500002, 8, 4, 10},
    {2, 7999998, 7999999, 9, 6, 10},
    {3, 8000001, 8000002, 8, 5, 10},
    {4, 8200000, 8200000, 7, 5, 10}
};

Review review(const Sample *samples, size_t count)
{
    if (!samples || !count || count > UINT32_MAX)
        return (Review){.issues = INVALID_INPUT};

    /* At most UINT32_MAX signed 32-bit durations fit in each sum. */
    int64_t base = 0, trial = 0;
    Review r = {.min_slack = INT64_MAX};
    for (size_t i = 0; i < count; ++i) {
        Sample s = samples[i];
        if (s.reference == INT32_MIN || s.candidate == INT32_MIN)
            return (Review){.issues = NONFINITE, .first_bad_tick = s.tick};

        unsigned issues = 0;
        if (s.tick != i + 1)
            issues |= ORDER;
        int64_t error = (int64_t)s.candidate - s.reference;
        if (error < 0)
            error = -error;
        if (error > r.max_error)
            r.max_error = error;
        if (error > 10)
            issues |= ERROR_LIMIT;
        if ((s.reference >= 8000000) != (s.candidate >= 8000000))
            issues |= BRANCH;

        if (s.base_ticks < 0 || s.base_ticks >= s.budget)
            issues |= BASE_TIME;
        if (s.trial_ticks < 0 || s.trial_ticks >= s.budget)
            issues |= TRIAL_TIME;
        if (issues && !r.issues)
            r.first_bad_tick = s.tick;
        r.issues |= issues;
        int64_t slack = (int64_t)s.budget - s.trial_ticks;
        if (slack < r.min_slack)
            r.min_slack = slack;
        base += s.base_ticks;
        trial += s.trial_ticks;
    }
    r.mean_base = (double)base / count;
    r.mean_trial = (double)trial / count;
    return r;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Sample samples[4];
    memcpy(samples, normal, sizeof samples);
    if (argc == 2 && strcmp(argv[1], "--fault") == 0)
        samples[1].trial_ticks = 11;
    else if (argc != 1)
        return 2;

    Review r = review(samples, 4);
    if (r.issues == NONFINITE || r.issues == INVALID_INPUT) {
        puts("FAIL invalid sample data");
        return 1;
    }
    printf("means=%.2f/%.2f trial_min_slack=%" PRId64 " max_error=%.7f\n",
           r.mean_base, r.mean_trial, r.min_slack, r.max_error / 1e7);
    if (r.issues == TRIAL_TIME)
        printf("FAIL tick %" PRIu32 " trial write outside budget\n", r.first_bad_tick);
    else
        puts(r.issues ? "FAIL sample review" : "PASS");
    return r.issues != 0;
}
#endif
