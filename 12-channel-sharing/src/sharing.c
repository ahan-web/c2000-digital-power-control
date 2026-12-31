#include "sharing.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static Status request(Snapshot in, double *amps)
{
    if (!isfinite(in.demand)) return BAD_INPUT;
    if ((in.mode == CP || in.mode == CR) && (!isfinite(in.volts) || in.volts <= 0))
        return BAD_INPUT;
    switch (in.mode) {
    case CC:
        *amps = in.demand;
        break;
    case CP:
        if (in.volts < 0.1) return LOW_V;
        *amps = in.demand / in.volts;
        break;
    case CR:
        if (in.demand < 0.1) return LOW_R;
        *amps = -in.volts / in.demand;
        break;
    case PULSE:
        *amps = in.start <= in.tick && in.tick < in.end ? in.demand : 0;
        break;
    default:
        return BAD_INPUT;
    }
    return isfinite(*amps) ? OK : BAD_INPUT;
}

Status audit(Snapshot in, Allocation *out)
{
    const double tol = 1e-9;
    *out = (Allocation){0};
    Status status = request(in, &out->total_a);
    if (status != OK) return status;
    for (int i = 0; i < 2; ++i)
        if (!isfinite(in.limit_a[i]) || in.limit_a[i] <= 0) return CAPACITY;
    double weight = 0.5;
    if (in.policy == WEIGHTED) {
        double capacity = in.limit_a[0] + in.limit_a[1];
        if (!isfinite(capacity)) return CAPACITY;
        weight = in.limit_a[0] / capacity;
    } else if (in.policy != EQUAL) return BAD_INPUT;
    out->ref_a[0] = weight * out->total_a;
    out->ref_a[1] = (1 - weight) * out->total_a;
    /* Match the replay's error order. At idle even NaN fails the exact-zero rule. */
    if (in.mode == PULSE && out->total_a == 0 &&
        (in.sample_a[0] != 0 || in.sample_a[1] != 0)) return PULSE_SAMPLE;

    /* Audit the allocation before using any measurement to judge it. */
    for (int sample = 0; sample <= 1; ++sample) {
        const double *a = sample ? in.sample_a : out->ref_a;
        for (int i = 0; i < 2; ++i) {
            if (!isfinite(a[i]) || fabs(a[i]) > in.limit_a[i] + tol) {
                out->channel = i + 1;
                if (!isfinite(a[i])) return BAD_INPUT;
                return sample ? SAMPLE_LIMIT : REQUEST_LIMIT;
            }
        }
        if (fabs((a[0] + a[1]) - out->total_a) > tol)
            return sample ? SAMPLE_SUM : REQUEST_SUM;
    }
    return OK;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Snapshot in = {CC, 4, 4, {3, 3}, EQUAL, 0, 0, 0, {2, 2}};
    if (argc == 2 && !strcmp(argv[1], "--fault")) {
        in.sample_a[0] += 1.25;
        in.sample_a[1] -= 1.25;
    } else if (argc != 1) return 2;
    Allocation out;
    Status result = audit(in, &out);
    printf("total=%g refs=%g,%g observed_sum=%g A\n", out.total_a,
           out.ref_a[0], out.ref_a[1], in.sample_a[0] + in.sample_a[1]);
    if (result == SAMPLE_LIMIT)
        printf("FAIL sample channel %d over %g A\n", out.channel, in.limit_a[out.channel - 1]);
    else if (result != OK) puts("FAIL invalid allocation or sample");
    else puts("PASS sums and channel limits");
    return result != OK;
}
#endif
