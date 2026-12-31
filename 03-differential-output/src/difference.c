#include "difference.h"
#include <stdio.h>
#include <string.h>

Evaluation evaluate(Circuit c, Group *group)
{
    if (!group || c.bus_mv <= 0 || c.emf_mv <= 0 || c.resistance_mohm <= 0 ||
        c.inductance_mh <= 0 || c.a_per_mille < 0 || c.a_per_mille > 1000 ||
        c.b_per_mille < 0 || c.b_per_mille > 1000 || (unsigned)c.prediction > DISCHARGE)
        return (Evaluation){.issues = INVALID};

    Evaluation r = {0};
    r.delta_uv = (int64_t)c.bus_mv * (c.a_per_mille - c.b_per_mille);
    int64_t drive_uv = r.delta_uv - (int64_t)c.emf_mv * 1000;
    int64_t drop_uv = (int64_t)c.resistance_mohm * c.initial_ma;
    r.steady_a = drive_uv / (1000.0 * c.resistance_mohm);
    r.slope_a_s = (drive_uv - drop_uv) / (1000.0 * c.inductance_mh);

    /* At 1 mA the drop in microvolts equals the resistance in milliohms. */
    if (drive_uv > c.resistance_mohm)
        r.actual = CHARGE;
    else if (drive_uv < -c.resistance_mohm)
        r.actual = DISCHARGE;
    else
        r.actual = ZERO;

    if (!group->seen)
        *group = (Group){true, r.delta_uv};
    if (group->delta_uv != r.delta_uv)
        r.issues |= DRIFT;
    if (r.actual != c.prediction)
        r.issues |= WRONG_DIRECTION;
    return r;
}

#ifndef LAB_NO_MAIN
static int show(const char *name, Circuit c, Group *group)
{
    const char *labels[] = {"zero", "charge", "discharge"};
    Evaluation r = evaluate(c, group);
    if (r.issues == INVALID) {
        puts("FAIL invalid circuit");
        return 1;
    }
    printf("%s delta=%.2f V steady=%+.3f A slope=%+.1f A/s %s %s", name,
           r.delta_uv / 1e6, r.steady_a, r.slope_a_s, labels[r.actual],
           r.issues ? "FAIL" : "PASS");
    if (r.issues & DRIFT)
        printf(" difference changed");
    if (r.issues & WRONG_DIRECTION)
        printf("%s predicted %s", r.issues & DRIFT ? "," : "", labels[c.prediction]);
    puts("");
    return r.issues != 0;
}

int main(int argc, char **argv)
{
    Group pair = {0}, other = {0};
    Circuit high = {16000,625,375,5000,2000,50,200,DISCHARGE};
    Circuit shift = {16000,750,500,5000,2000,50,200,DISCHARGE};
    if (argc == 2 && !strcmp(argv[1], "--fault")) {
        high.prediction = CHARGE;
        return show("positive_only", high, &pair);
    }
    if (argc == 2 && !strcmp(argv[1], "--drift")) {
        int failed = show("high", high, &pair);
        ++shift.a_per_mille;
        return failed | show("drift", shift, &pair);
    }
    if (argc != 1)
        return 2;
    int failed = show("low", (Circuit){16000,625,375,3000,2000,50,0,CHARGE}, &pair);
    failed |= show("high", high, &pair);
    failed |= show("shift", shift, &pair);
    failed |= show("balance", (Circuit){16000,625,375,4000,2000,50,0,ZERO}, &pair);
    failed |= show("equal", (Circuit){16000,375,375,4000,2000,50,0,DISCHARGE}, &other);
    return failed;
}
#endif
