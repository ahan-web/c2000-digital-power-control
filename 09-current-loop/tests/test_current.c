#include "current.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    Loop ok = {1, 0}, bad = ok;
    for (int k = 0; k < 7; ++k) {
        Output y = update(&ok, step[k], false);
        Output z = update(&bad, step[k], true);
        assert(fabs(ok.x_v - step[k].expected_v) < 1e-9);
        if (k < 3) assert(ok.x_v == bad.x_v);
        if (k == 1) assert(y.ip_v == -1 && y.pi_v == 1 && y.raw_v == 4.5);
        if (k == 3) assert(bad.x_v == 7.5 && z.duty == y.duty);
        if (k == 5) assert(y.duty < 0.70);
    }
    Loop lower = {1, 0}, duty_only = lower;
    Output y = update(&lower, (Sample){-21, 1, 4, -10}, false);
    assert(y.limited_v == -5 && fabs(y.duty - 0.10) < 1e-9 && lower.residual_v == 2);
    update(&lower, step[0], false);
    assert(lower.x_v == -9);
    y = update(&duty_only, (Sample){2.8, 1, 4, 1.9}, false);
    assert(fabs(y.duty - 0.70) < 1e-9 && duty_only.residual_v == 0);
    const double expected[2][5] = {
        {0.2, 0.44, 0.648, 0.8016, 0.90272},
        {0.6, 0.92, 1.064, 1.1088, 1.10496}
    };
    for (int pi = 0; pi <= 1; ++pi) {
        double values[5];
        plant(pi, values);
        for (int i = 0; i < 5; ++i) assert(fabs(values[i] - expected[pi][i]) < 1e-9);
    }
    Margin m = margins();
    assert(fabs(m.cycles - 0.09989269228140733) < 1e-9);
    assert(fabs(m.phase_deg - 59.27515756985554) < 1e-9);
    assert(fabs(m.delayed_deg - 23.313788348548897) < 1e-9);
    assert(fabs(m.phase_deg - m.delayed_deg - 360 * m.cycles) < 1e-9);
    assert(m.phase_deg > 45 && m.delayed_deg < 45);
    puts("PASS current tests");
    return 0;
}
