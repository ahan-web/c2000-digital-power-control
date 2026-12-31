#include "voltage.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

struct observation observe(int32_t plus_mv, int32_t minus_mv, int32_t current_ma,
                           uint16_t lead_mohm)
{
    const double cv = 4200;
    double terminal = (double)plus_mv - minus_mv;
    double tap = plus_mv + (double)current_ma * lead_mohm / 1000;
    double common = (tap + minus_mv) / 2;
    double output = 500 + 0.5 * (tap - minus_mv);

    if (tap < 0 || tap > 8000 || minus_mv < 0 || minus_mv > 8000)
        return (struct observation){common, NAN, TAP_RANGE};
    if (common < 1000 || common > 6000)
        return (struct observation){common, NAN, COMMON_RANGE};
    if (output < 200 || output > 3100)
        return (struct observation){common, NAN, OUTPUT_RANGE};
    if (output < 0 || output > 3000)
        return (struct observation){common, NAN, ADC_RANGE};

    double feedback = (output - 500) / 0.5;
    enum decision result = AGREE;
    if (feedback >= cv && terminal < cv)
        result = EARLY_CV;
    if (feedback < cv && terminal >= cv)
        result = LATE_CV;
    return (struct observation){common, feedback, result};
}

/* The fixture has consecutive ticks starting at zero. */
int first_failure(const struct observation *samples, int count)
{
    for (int i = 0; i < count; ++i)
        if (samples[i].decision != AGREE)
            return i;
    return -1;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    int lift_mv = 0;
    uint16_t lead_mohm = 0;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        lead_mohm = 60;
    else if (argc == 2 && !strcmp(argv[1], "lift"))
        lift_mv = 700;
    else if (argc != 1)
        return 2;

    const struct { int plus, minus, ma; } taps[] = {
        {5200, 1200, 1000}, {7400, 3400, 1000}, {7700, 3600, 2000}, {7950, 3750, 0}
    };
    const char *reason[] = {"agree", "early-CV", "late-CV", "tap-range",
                            "common-range", "output-range", "adc-range"};
    enum { COUNT = sizeof taps / sizeof taps[0] };
    struct observation readings[COUNT];
    for (int tick = 0; tick < COUNT; ++tick) {
        int p = taps[tick].plus + lift_mv, m = taps[tick].minus + lift_mv;
        struct observation r = observe(p, m, taps[tick].ma, lead_mohm);
        readings[tick] = r;
        printf("tick=%d terminal=%d common=%.0f feedback=", tick, p - m, r.common_mv);
        if (isnan(r.feedback_mv))
            printf("invalid");
        else
            printf("%.0f", r.feedback_mv);
        printf(" %s\n", reason[r.decision]);
    }
    int first = first_failure(readings, COUNT);
    if (first < 0)
        puts("first_failure=none");
    else
        printf("first_failure=%d\n", first);
    return first >= 0;
}
#endif
