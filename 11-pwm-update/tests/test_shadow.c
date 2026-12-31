#include "shadow.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    const Pair base = {160, 2, 2, 1, 799, 16000, 4500, {18250, 19750}};
    Pair p = base;
    Schedule s;
    assert(schedule(p, &s) == PAIRED);
    assert(s.count[0] == 545 && s.count[1] == 320);
    assert(s.period == 20000UL * p.sys_mhz && s.load[0] == s.period);
    p.write_ns[1] = 20250;
    assert(schedule(p, &s) == SPLIT && s.load[1] == 2 * s.period);
    p.write_ns[1] = 20000;
    assert(schedule(p, &s) == TIE);
    p.write_ns[0] = 19999;
    p.write_ns[1] = 20001;
    assert(schedule(p, &s) == SPLIT);
    p.write_ns[0] = 21000;
    assert(schedule(p, &s) == PAIRED && s.load[0] == 2 * s.period);
    p = (Pair){160, 1, 2, 1, 799, 16000, 4500, {8250, 8750}};
    assert(schedule(p, &s) == MODULE);
    p = base;
    p.bus_mv = 0;
    assert(schedule(p, &s) == LINK);
    p = base;
    p.command_mv = 4519;
    assert(schedule(p, &s) == PAIRED && s.count[0] == 545);
    p.command_mv = 9000;
    assert(schedule(p, &s) == PAIRED && s.count[0] == 560);
    p.command_mv = -12000;
    assert(schedule(p, &s) == PAIRED && s.count[0] == 80);
    p.tbprd = 4;
    assert(schedule(p, &s) == EDGE);
    p = base;
    p.sys_mhz = 150;
    p.write_ns[0] = 21333;
    p.write_ns[1] = 21334;
    assert(schedule(p, &s) == SPLIT && s.period == 3200000);
    p.hsp_div = 0;
    assert(schedule(p, &s) == TIME_BASE);
    p.module_div = 0;
    assert(schedule(p, &s) == CLOCK);
    puts("PASS shadow tests");
    return 0;
}
