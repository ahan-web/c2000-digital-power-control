#include "current.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const Sample step[7] = {
    {1, 1, 4, 1}, {2, 1, 4, 1.5}, {6, 1, 4, 4}, {6, 1, 4, 5.5},
    {-1, 1, 4, 2.75}, {-1, 1, 4, 1.375}, {1, 1, 4, 1.375}
};

Output update(Loop *s, Sample in, bool reverse)
{
    double error = in.ref_a - in.measured_a;
    s->x_v += 0.5 * error + (reverse ? -0.5 : 0.5) * s->residual_v;
    double raw = in.terminal_v + s->x_v - in.measured_a;
    double limited = fmin(5, fmax(-5, raw));
    /* Only the voltage limiter contributes to the next update. */
    s->residual_v = limited - raw;
    double duty = fmin(0.70, fmax(0.10, 0.4 + limited / 16));
    return (Output){-in.measured_a, error, raw, limited, duty};
}

void plant(bool pi, double y[5])
{
    double state = 0, measured = 0;
    for (int k = 0; k < 5; ++k) {
        double error = 1 - measured;
        state += 0.5 * error;
        double command = state + (pi ? error : -measured);
        measured = 0.8 * measured + 0.4 * command;
        y[k] = measured;
    }
}

Margin margins(void)
{
    const double pi = acos(-1);
    double lo = 0, hi = pi, w = 0, phase = 0;
    for (int k = 0; k < 60; ++k) {
        w = (lo + hi) / 2;
        /* 1 + 0.5/(1 - exp(-iw)) = 1.25 - i*0.25*cot(w/2). */
        double imag = -0.25 / tan(w / 2);
        double dx = cos(w) - 0.8, dy = sin(w);
        phase = atan2(imag, 1.25) - atan2(dy, dx);
        if (0.4 * hypot(1.25, imag) > hypot(dx, dy))
            lo = w;
        else
            hi = w;
    }
    double pm = 180 + phase * 180 / pi;
    return (Margin){w / (2 * pi), pm, pm - w * 180 / pi};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    bool reverse = argc == 2 && !strcmp(argv[1], "--fault");
    if (argc != 1 && !reverse) return 2;
    for (int pi = 0; pi <= 1; ++pi) {
        double y[5];
        plant(pi, y);
        printf("%s", pi ? "PI" : "I-P");
        for (int k = 0; k < 5; ++k) printf(" %.3f", y[k]);
        putchar('\n');
    }
    Margin m = margins();
    printf("cycles/sample=%.4f PM=%.2f delayed=%.2f deg\n",
           m.cycles, m.phase_deg, m.delayed_deg);
    Loop loop = {1, 0};
    puts("k x P_ip P_pi raw limited duty");
    for (int k = 0; k < 7; ++k) {
        Output y = update(&loop, step[k], reverse);
        printf("%d %g %g %g %g %g %.6f\n", k, loop.x_v, y.ip_v, y.pi_v,
               y.raw_v, y.limited_v, y.duty);
        if (!(fabs(loop.x_v - step[k].expected_v) <= 1e-9)) {
            printf("FAIL k=%d integrator=%g expected=%g\n", k, loop.x_v, step[k].expected_v);
            return 1;
        }
    }
    puts("PASS integrator trace");
    return 0;
}
#endif
