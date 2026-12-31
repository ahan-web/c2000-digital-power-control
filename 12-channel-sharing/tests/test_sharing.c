#include "sharing.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    Snapshot in = {CC, 4, 4, {3, 3}, EQUAL, 0, 0, 0, {2, 2}};
    Allocation a;
    assert(audit(in, &a) == OK && a.total_a == 4 && a.ref_a[0] == 2);
    in.sample_a[0] = 1.5;
    assert(audit(in, &a) == SAMPLE_SUM);
    in.sample_a[1] = 2.5;
    assert(audit(in, &a) == OK);  /* No requirement for individual tracking. */
    in.limit_a[0] = 1.5;
    in.limit_a[1] = 2.5;
    assert(audit(in, &a) == REQUEST_LIMIT && a.channel == 1);
    in.policy = WEIGHTED;
    assert(audit(in, &a) == OK && a.ref_a[0] == 1.5 && a.ref_a[1] == 2.5);
    in = (Snapshot){CC, 4, 4, {3, 3}, EQUAL, 0, 0, 0, {3.25, 0.75}};
    assert(audit(in, &a) == SAMPLE_LIMIT && a.channel == 1);
    in = (Snapshot){CP, 16, 4, {3, 3}, EQUAL, 0, 0, 0, {2, 2}};
    assert(audit(in, &a) == OK && a.total_a == 4);
    in.volts = 0.01;
    assert(audit(in, &a) == LOW_V);
    in.volts = 0.1;
    assert(audit(in, &a) == REQUEST_LIMIT && fabs(a.total_a - 160) < 1e-9);
    in = (Snapshot){CR, 1, 4, {3, 3}, EQUAL, 0, 0, 0, {-2, -2}};
    assert(audit(in, &a) == OK && a.total_a == -4);
    in.demand = 0.01;
    assert(audit(in, &a) == LOW_R);
    in.demand = 0.1;
    assert(audit(in, &a) == REQUEST_LIMIT && fabs(a.total_a + 40) < 1e-9);
    in = (Snapshot){PULSE, 4, 4, {3, 3}, EQUAL, 7, 5, 8, {2, 2}};
    for (in.tick = 5; in.tick < 8; ++in.tick) assert(audit(in, &a) == OK);
    assert(audit(in, &a) == PULSE_SAMPLE);
    in.sample_a[0] = in.sample_a[1] = 0;
    assert(audit(in, &a) == OK);
    in.sample_a[0] = 1e-10;
    assert(audit(in, &a) == PULSE_SAMPLE);
    in.sample_a[1] = NAN;
    in.sample_a[0] = 0;
    assert(audit(in, &a) == PULSE_SAMPLE);
    in.sample_a[1] = 1e-10;
    in.mode = CC;
    in.demand = 0;
    assert(audit(in, &a) == OK);
    in.sample_a[1] = NAN;
    assert(audit(in, &a) == BAD_INPUT && a.channel == 2);
    in.limit_a[0] = 0;
    assert(audit(in, &a) == CAPACITY);
    puts("PASS sharing tests");
    return 0;
}
