#include "shunt.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum verdict assess(double reference_a, double feedback_a)
{
    const double limit = 0.0025;
    if (!isfinite(reference_a) || !isfinite(feedback_a))
        return INVALID;
    if ((reference_a > limit && feedback_a <= 0) ||
        (reference_a < -limit && feedback_a >= 0))
        return POLARITY;
    if (fabs(feedback_a - reference_a) > limit + 1e-12)
        return reference_a == 0 ? ZERO_OFFSET : MAGNITUDE;
    return OK;
}

uint16_t nearest_code(double counts)
{
    if (!(counts > 0))
        return 0;
    if (counts >= 4095)
        return 4095;
    uint16_t code = (uint16_t)floor(counts);
    double fraction = counts - code;
    if (fraction > 0.5 || (fraction == 0.5 && (code & 1u)))
        ++code;
    return code;
}

struct reading sample(double reference_a, enum injection fault)
{
    if (!isfinite(reference_a) || (unsigned)fault > OVERDRIVE)
        return (struct reading){INVALID, 0, NAN};

    const double gain = fault == OVERDRIVE ? 120 : 40;
    const double offset = fault == OFFSET ? 0.008 : 0;
    double current = fault == REVERSE ? -reference_a : reference_a;
    double volts = 2.048 + offset + current * 0.005 * gain;
    /* Bound the conversion before narrowing, including a tie at either rail. */
    uint16_t code = nearest_code(fmin(4.095, fmax(0, volts)) / 0.001);
    if (code == 0 || code == 4095)
        return (struct reading){RAIL, code, NAN};

    double feedback = (code * 0.001 - 2.048) / (40 * 0.005);
    return (struct reading){assess(reference_a, feedback), code, feedback};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    enum injection fault = CLEAN;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        fault = REVERSE;
    else if (argc == 2 && !strcmp(argv[1], "offset"))
        fault = OFFSET;
    else if (argc == 2 && !strcmp(argv[1], "overdrive"))
        fault = OVERDRIVE;
    else if (argc != 1)
        return 2;

    const struct { const char *name; double amps; } points[] = {
        {"zero", 0}, {"charge", 4}, {"discharge", -4},
        {"holdout", 1.237}, {"near_zero", -0.013}
    };
    const char *reason[] = {"ok", "rail", "polarity", "zero-offset", "magnitude", "invalid"};
    int failed = 0;
    for (size_t i = 0; i < sizeof points / sizeof points[0]; ++i) {
        struct reading r = sample(points[i].amps, fault);
        printf("%s code=%u feedback=", points[i].name, (unsigned)r.code);
        if (r.result == RAIL || r.result == INVALID)
            printf("invalid");
        else
            printf("%+.3f A", r.feedback_a);
        printf(" %s\n", reason[r.result]);
        failed |= r.result != OK;
    }
    return failed;
}
#endif
