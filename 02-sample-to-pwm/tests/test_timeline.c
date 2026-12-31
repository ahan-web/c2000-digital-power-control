#include "timeline.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Stamp rows[] = {{LOAD,30}, {HOLD,8}, {WRITE,24}, {READY,14},
                    {TRIGGER,4}, {EDGE,36}, {ENTRY,10}, {READ,15}};
    Timing r = inspect(rows, COUNT);
    assert(!r.issues && r.slack == 1 && r.margin == 6);
    rows[2].tick = 30;
    r = inspect(rows, COUNT);
    assert(r.issues == LATE && r.margin == 0 && r.order[5] == LOAD);
    rows[0] = (Stamp){WRITE,30};
    rows[2] = (Stamp){LOAD,30};
    r = inspect(rows, COUNT);
    assert(r.issues == LATE && r.order[5] == WRITE);
    rows[7].tick = 14;
    rows[0].tick = 29;
    assert(!inspect(rows, COUNT).issues);
    rows[7].tick = 12;
    rows[0].tick = 22;
    r = inspect(rows, COUNT);
    assert(r.issues == EARLY && r.slack == -2 && r.margin == 8);
    rows[0].tick = 31;
    assert(inspect(rows, COUNT).issues == (EARLY | LATE));
    rows[0].tick = 12;
    assert(inspect(rows, COUNT).issues == INVALID);
    rows[0] = (Stamp){READ,20};
    assert(inspect(rows, COUNT).issues == INVALID);
    assert(inspect(rows, COUNT-1).issues == INVALID);
    Stamp wide[] = {{TRIGGER,INT32_MIN}, {HOLD,INT32_MIN+1}, {READY,INT32_MIN+2},
                    {ENTRY,0}, {READ,INT32_MAX-1}, {WRITE,INT32_MAX},
                    {LOAD,INT32_MIN+3}, {EDGE,1}};
    r = inspect(wide, COUNT);
    assert(r.issues == LATE && r.slack > INT32_MAX && r.margin < INT32_MIN);
    puts("PASS");
}
