#include "takeover.h"
#include <stdio.h>
#include <string.h>

const Sample steps[12] = {
    {1,  1, 4200, 4000,  2000, false,  2000},
    {1,  1, 4200, 4180,  2000, false,  2000},
    {1,  1, 4200, 4200,  2000, true,   2000},
    {1,  1, 4200, 4240,  2000, true,   1940},
    {1,  1, 4200, 4190,  2000, true,   1995},
    {1,  1, 4200, 4170,  2000, true,   2000},
    {2, -1, 3600, 4000, -2000, false, -2000},
    {2, -1, 3600, 3620, -2000, false, -2000},
    {2, -1, 3600, 3600, -2000, true,  -2000},
    {2, -1, 3600, 3560, -2000, true,  -1940},
    {2, -1, 3600, 3610, -2000, true,  -1995},
    {3,  1, 4200, 4170,  2000, true,   2000}
};

bool select_ref(Controller *state, Sample in, Fault fault, Selection *result)
{
    if (in.direction != 1 && in.direction != -1) return false;
    bool entry = !state->seen || in.step != state->step;
    bool cv = state->cv && (!entry || fault == STALE);
    int32_t error_mv = (int32_t)in.target_mv - in.sense_mv;
    int32_t distance = -error_mv * in.direction;
    if (fault == REVERSE) distance = -distance;
    bool event = !cv && distance >= (entry ? -50 : 0);

    int32_t cc = (int32_t)in.cc_ma * 1000;
    int32_t p = (int32_t)in.sense_mv * 1000;
    int64_t x = state->x_ua;
    if (event) {
        cv = true;
        x = fault == COLD ? 0 : cc + p;
    } else if (cv) {
        x += (int64_t)error_mv * 500;  /* 0.5 A/V per update */
    }
    if (x < INT32_MIN || x > INT32_MAX) return false;
    int64_t ref = cv ? x - p : cc;
    int32_t limit = cc < 0 ? -cc : cc;
    if (ref > limit) ref = limit;
    if (ref < -limit) ref = -limit;
    *state = (Controller){in.step, true, cv, (int32_t)x};
    *result = (Selection){event, (int32_t)ref};
    return true;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Fault fault = NORMAL;
    if (argc == 2 && !strcmp(argv[1], "--fault")) fault = COLD;
    else if (argc != 1) return 2;
    Controller state = {0};
    for (int k = 0; k < 12; ++k) {
        Sample row = steps[k];
        Selection out;
        if (!select_ref(&state, row, fault, &out)) {
            puts("FAIL invalid direction or state overflow");
            return 1;
        }
        printf("k=%d step=%u event=%d %s %.3f A\n", k, (unsigned)row.step,
               out.event, state.cv ? "CV" : "CC", out.ref_ua / 1e6);
        if (state.cv != row.expect_cv || out.ref_ua != (int32_t)row.expected_ma * 1000) {
            printf("FAIL k=%d expected %s %.3f A\n", k, row.expect_cv ? "CV" : "CC",
                   row.expected_ma / 1000.0);
            return 1;
        }
    }
    puts("PASS ownership and reference");
    return 0;
}
#endif
