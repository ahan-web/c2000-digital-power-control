#include "filter.h"
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <string.h>

Trace replay(const Update *rows, size_t count, bool cascade, bool fixed_gain)
{
    Trace t = {.step = NONE, .crossing = NONE, .expected_crossing = NONE, .mismatch = NONE};
    if (!rows || count > MAX_UPDATES)
        return t;
    double history[3] = {0};
    double state = 0, sum = 0;
    int reports = 0;
    for (int n = 0; n < (int)count; ++n) {
        Update row = rows[n];
        /* Leave headroom for the window sum and all eight accumulations. */
        if (!(fabs(row.amps) <= DBL_MAX / 16 && fabs(row.expected_a) <= DBL_MAX / 16))
            return t;
        if (row.step) {
            if (t.step != NONE)
                return t;
            t.step = n;
        }
        state += 0.5 * (row.amps - state);
        history[0] = history[1];
        history[1] = history[2];
        history[2] = cascade ? state : row.amps;
        bool early = reports < 2;
        double feedback = early ? (history[0] + history[1] + history[2]) / 3 : state;
        double gain = early || fixed_gain ? 0.25 : 0.5;
        sum += gain * (6 - feedback);
        t.points[n] = (Reading){reports, state, feedback, gain, sum};
        if (t.step == NONE && (feedback >= 3 || row.expected_a >= 3))
            return t;
        if (t.mismatch == NONE && fabs(feedback - row.expected_a) > 1e-9)
            t.mismatch = n;
        if (t.crossing == NONE && feedback >= 3)
            t.crossing = n;
        if (t.expected_crossing == NONE && row.expected_a >= 3)
            t.expected_crossing = n;
        if (row.report_after)
            ++reports;
    }
    t.valid = t.step != NONE;
    return t;
}

bool passed(const Trace *t)
{
    return t->valid && t->mismatch == NONE && t->crossing == t->expected_crossing;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    const Update rows[] = {
        {0,0,0,0}, {0,0,1,0}, {6,1,0,2}, {6,0,1,4},
        {7,0,0,5.75}, {5,0,1,5.375}, {6,0,0,5.6875}, {6,0,1,5.84375}
    };
    bool cascade = argc == 2 && !strcmp(argv[1], "--fault");
    bool fixed = argc == 2 && !strcmp(argv[1], "--fixed-gain");
    if (argc != 1 && !cascade && !fixed)
        return 2;
    size_t count = sizeof rows / sizeof *rows;
    Trace t = replay(rows, count, cascade, fixed);
    if (!t.valid) {
        puts("FAIL invalid trace");
        return 1;
    }
    for (size_t n = 0; n < count; ++n) {
        Reading p = t.points[n];
        printf("%zu reports=%d LP=%g feedback=%g k=%g sum=%.10g\n",
               n, p.reports, p.low_pass, p.feedback, p.gain, p.sum);
    }
    if (t.crossing == NONE)
        puts("half_delay=None updates");
    else
        printf("half_delay=%d updates\n", t.crossing - t.step);
    if (t.mismatch != NONE) {
        int n = t.mismatch;
        printf("FAIL n=%d expected=%g got=%g A\n", n, rows[n].expected_a, t.points[n].feedback);
    } else
        puts(passed(&t) ? "PASS" : "FAIL half-delay mismatch");
    return !passed(&t);
}
#endif
