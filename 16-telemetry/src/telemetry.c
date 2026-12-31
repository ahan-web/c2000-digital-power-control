#include "telemetry.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

const Interval square[4] = {
    {0, 1,  3,  3, 8, 1}, {1, 2,  3,  3, 8, 1},
    {2, 3, -1, -1, 8, 1}, {3, 4, -1, -1, 8, 1}
};

typedef struct { int64_t charge, energy; } Totals;

static void integrate(Totals *sum, int64_t amps, int64_t volts, int64_t seconds)
{
    sum->charge += amps * seconds;
    sum->energy += volts * amps * seconds;
}

static int differs(Totals a, Totals b)
{
    return a.charge != b.charge || a.energy != b.energy;
}

int audit(const Interval *rows, size_t count, FILE *out)
{
    /* Each update divides by four. 40 fractional bits preserve 20 updates. */
    const int64_t scale = INT64_C(1) << 40;
    Totals full = {0}, held = {0}, fixed = {0};
    int64_t peak = 0, shown_peak = 0, shown_error = 0;
    const Interval *last = NULL;
    size_t lost = 0;
    if (!count || count > 20 || rows[0].sent != 1) {
        fputs("INVALID window or first report\n", out);
        return 1;
    }
    for (size_t i = 0; i < count; ++i) {
        const Interval *r = &rows[i];
        int64_t dt = (int64_t)r->end_s - r->start_s;
        if (dt <= 0 || (i && r->start_s != rows[i-1].end_s) ||
            (r->sent != 0 && r->sent != 1)) {
            fprintf(out, "INVALID interval=%zu\n", i);
            return 1;
        }
        /* The entire contiguous span is < 2^32 s at at most 2^30 W. */
        integrate(&full, r->feedback_a, r->voltage_v, dt);
        int64_t error = (int64_t)r->feedback_a - r->target_a;
        if (llabs(error) > peak)
            peak = llabs(error);
        if (r->sent) {
            if (!last || last->target_a != r->target_a)
                shown_error = 0;
            shown_error = (3 * shown_error + error * scale) / 4;
            if (llabs(shown_error) > shown_peak)
                shown_peak = llabs(shown_error);
            last = r;
            integrate(&fixed, last->feedback_a, last->voltage_v, 1);
        } else {
            ++lost;
        }
        integrate(&held, last->feedback_a, last->voltage_v, dt);
    }
    int tracking = peak * 10 > 3;
    int hold_bias = differs(full, held), fixed_bias = differs(full, fixed);
    int fail = tracking || hold_bias || fixed_bias;
    fprintf(out, "peak_A=%" PRId64 "/%.3f lost=%zu full=%" PRId64 "C,%" PRId64
            "J hold=%" PRId64 "C,%" PRId64 "J fixed=%" PRId64 "C,%" PRId64 "J %s",
            peak, (double)shown_peak / scale, lost, full.charge, full.energy,
            held.charge, held.energy, fixed.charge, fixed.energy, fail ? "FAIL" : "PASS");
    if (tracking)
        fputs(10 * shown_peak <= 3 * scale ? " hidden-error" : " tracking-error", out);
    if (hold_bias)
        fputs(" hold-bias", out);
    if (fixed_bias)
        fputs(" fixed-bias", out);
    fputc('\n', out);
    return fail;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Interval trace[4];
    memcpy(trace, square, sizeof trace);
    if (argc == 2 && !strcmp(argv[1], "--fault")) {
        for (size_t i = 0; i < 4; ++i)
            trace[i].feedback_a += i % 2 ? -1 : 1;
    } else if (argc != 1) {
        return 2;
    }
    return audit(trace, 4, stdout);
}
#endif
