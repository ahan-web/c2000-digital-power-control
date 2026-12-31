#include "filter.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    Update rows[] = {
        {0,0,0,0}, {0,0,1,0}, {6,1,0,2}, {6,0,1,4},
        {7,0,0,5.75}, {5,0,1,5.375}, {6,0,0,5.6875}, {6,0,1,5.84375}
    };
    Trace normal = replay(rows, 8, false, false);
    Trace fixed = replay(rows, 8, false, true);
    Trace cascade = replay(rows, 8, true, false);
    assert(passed(&normal) && passed(&fixed) && !passed(&cascade));
    assert(normal.points[3].reports == 1 && normal.points[3].feedback == 4);
    assert(normal.points[4].reports == 2 && normal.points[4].feedback == 5.75);
    assert(normal.crossing - normal.step == 1 && normal.points[7].sum == 5.171875);
    for (int i = 0; i < 8; ++i)
        assert(fixed.points[i].feedback == normal.points[i].feedback);
    assert(fixed.points[7].sum == 4.8359375);
    assert(cascade.mismatch == 2 && cascade.points[2].feedback == 1);
    assert(cascade.crossing - cascade.step == 2 && cascade.points[7].sum == 5.796875);
    assert(cascade.points[7].feedback == normal.points[7].feedback);
    rows[3].report_after = false;
    Trace late = replay(rows, 8, false, false);
    assert(late.mismatch == 4 && fabs(late.points[4].feedback - 19.0/3) < 1e-12);
    assert(!replay(rows, 2, false, false).valid);
    rows[4].step = true;
    assert(!replay(rows, 8, false, false).valid);
    Update edge = {9,true,false,3-1e-10};
    Trace near = replay(&edge, 1, false, false);
    assert(near.mismatch == NONE && near.crossing == 0 && !passed(&near));
    Update premature[] = {{9,false,false,3}, {9,true,false,6}};
    assert(!replay(premature, 2, false, false).valid);
    edge.amps = NAN;
    assert(!replay(&edge, 1, false, false).valid);
    puts("PASS");
}
