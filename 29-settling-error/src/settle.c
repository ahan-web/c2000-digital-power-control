#include "settle.h"
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

struct estimate budget(struct transition step, double acquisition_us, uint16_t count)
{
    if (!count || !(acquisition_us >= 0 && acquisition_us <= 2) ||
        (step.channel != CC && step.channel != CV))
        return (struct estimate){.flags = INVALID};

    double decay = exp(-acquisition_us / 0.1);
    double residual = (double)step.previous_uv - step.target_uv;
    double sum = 0;
    struct estimate r = {0};
    for (uint16_t i = 0; i < count; ++i) {
        residual *= decay;
        if (!i)
            r.first_uv = residual;
        sum += residual;
    }
    double mean_uv = sum / count;
    double slope = step.channel == CC ? 0.2 : 0.5;
    double limit = step.channel == CC ? 250 : 100;
    const double half_lsb_uv = 4096000.0 / 524288;
    double fixed_uv = 10 + 8 + 6; /* Offset, gain and reference. */
    if (step.channel == CC)
        fixed_uv += 5 + 4; /* Shunt and thermal shift. */

    r.bias = mean_uv / slope;
    r.bound = (fixed_uv + half_lsb_uv + fabs(mean_uv)) / slope;
    r.rms = hypot(3, 4) / sqrt(count) / slope;
    r.age_us = ((uint32_t)count - 1) * 2 + 1;

    if (fabs(r.first_uv) > half_lsb_uv)
        r.flags |= SETTLING;
    if (r.bound > limit)
        r.flags |= BUDGET;
    if (r.age_us > 8)
        r.flags |= AGE;
    /* Both comparisons use signed ADC bias before adding other errors. */
    double gap_uv = (double)step.reference_uv - step.target_uv;
    if (step.channel == CV && gap_uv > 0 && mean_uv >= gap_uv)
        r.flags |= EARLY_CV;
    if (step.channel == CC && fabs(gap_uv - mean_uv) / slope > limit)
        r.flags |= CC_ERROR;
    return r;
}

#ifndef LAB_NO_MAIN
static void print_flags(unsigned flags)
{
    const char *labels[] = {"settling", "budget", "age", "early-CV", "CC-error", "invalid"};
    const char *separator = "";
    if (!flags)
        printf("ok");
    for (size_t i = 0; i < sizeof labels / sizeof labels[0]; ++i) {
        if (flags & (1u << i)) {
            printf("%s%s", separator, labels[i]);
            separator = ",";
        }
    }
    putchar('\n');
}

int main(int argc, char **argv)
{
    double us = 1.3;
    uint16_t count = 4;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        us = 0.8;
    else if (argc == 2 && !strcmp(argv[1], "long"))
        count = 8;
    else if (argc != 1)
        return 2;

    const struct transition rows[] = {
        {CC, 1210000, 1200000, 1200000}, {CC, 2000000, 1200000, 1200000},
        {CV, 2900000, 2100000, 2100050}, {CV, 1300000, 2100000, 2100050}
    };
    int failed = 0;
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        struct estimate r = budget(rows[i], us, count);
        printf("%s first=%+.3f bias=%+.3f bound=%.3f rms=%.3f age=%" PRIu32 " ",
               rows[i].channel == CC ? "CC" : "CV", r.first_uv, r.bias, r.bound, r.rms, r.age_us);
        print_flags(r.flags);
        failed |= r.flags != 0;
    }
    return failed;
}
#endif
