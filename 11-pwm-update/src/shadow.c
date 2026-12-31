#include "shadow.h"
#include <stdio.h>
#include <string.h>

Status schedule(Pair in, Schedule *out)
{
    if (!in.sys_mhz || (in.module_div != 1 && in.module_div != 2)) return CLOCK;
    if (!in.hsp_div || !in.clk_div || in.tbprd < 2) return TIME_BASE;
    if (in.sys_mhz > 100 * in.module_div) return MODULE;
    if (in.bus_mv <= 0) return LINK;

    uint32_t ticks = (uint32_t)in.tbprd + 1;
    int64_t bus = in.bus_mv;
    int64_t numerator = 4 * bus + 10 * (int64_t)in.command_mv;
    if (numerator < bus) numerator = bus;
    if (numerator > 7 * bus) numerator = 7 * bus;
    out->count[0] = (uint32_t)(numerator * ticks / (10 * bus));
    out->count[1] = ticks * 2 / 5;
    for (int i = 0; i < 2; ++i)
        if (!out->count[i] || out->count[i] >= in.tbprd) return EDGE;

    /* Scale both sides before testing ties. No rounded nanoseconds here. */
    out->period = (uint64_t)ticks * in.module_div * in.hsp_div * in.clk_div * 1000;
    for (int i = 0; i < 2; ++i) {
        uint64_t t = (uint64_t)in.write_ns[i] * in.sys_mhz;
        if (t % out->period == 0) return TIE;
        out->load[i] = (t / out->period + 1) * out->period;
    }
    return out->load[0] == out->load[1] ? PAIRED : SPLIT;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Pair pair = {160, 2, 2, 1, 799, 16000, 4500, {18250, 19750}};
    if (argc == 2 && !strcmp(argv[1], "--fault")) pair.write_ns[1] += 500;
    else if (argc != 1) return 2;
    Schedule s;
    Status status = schedule(pair, &s);
    if (status != PAIRED && status != SPLIT) {
        puts("FAIL invalid inputs or unresolved write");
        return 1;
    }
    double scale = pair.sys_mhz;
    printf("period_ns=%g compare=%lu,%lu loads_ns=%g,%g\n",
           s.period / scale, (unsigned long)s.count[0], (unsigned long)s.count[1],
           s.load[0] / scale, s.load[1] / scale);
    puts(status == PAIRED ? "PASS same zero" : "FAIL different load cycles");
    return status != PAIRED;
}
#endif
