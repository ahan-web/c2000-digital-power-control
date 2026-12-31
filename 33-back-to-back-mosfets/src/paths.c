#include "paths.h"
#include <stdio.h>
#include <string.h>

const Switch normal[5] = {
    {SINGLE, OFF, ABSENT, FORWARD},
    {SOURCE, ON, ON, BOTH},
    {SOURCE, OFF, OFF, NEITHER},
    {DRAIN, ON, ON, BOTH},
    {DRAIN, OFF, OFF, NEITHER}
};

static int element(enum State state, enum Direction diode)
{
    switch (state) {
    case ON:
    case SHORT: return LR | RL;
    case OFF: return diode;
    default: return -1;
    }
}

Result evaluate(Switch row)
{
    const Result unknown = {-1, 0};
    if (row.require != NEITHER && row.require != BOTH && row.require != FORWARD)
        return unknown;
    int paths;
    if (row.layout == SINGLE) {
        if (row.q2 != ABSENT)
            return unknown;
        paths = element(row.q1, LR);
        if (paths < 0)
            return unknown;
    } else if (row.layout == SOURCE || row.layout == DRAIN) {
        /* Common sources point both diodes out from the midpoint. */
        int left = element(row.q1, row.layout == SOURCE ? RL : LR);
        int right = element(row.q2, row.layout == SOURCE ? LR : RL);
        if (left < 0 || right < 0)
            return unknown;
        paths = left & right;
    } else {
        return unknown;
    }
    return (Result){paths, (unsigned)paths ^ row.require};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    const char *layout[] = {"single", "source", "drain"};
    const char *state[] = {"unknown", "off", "on", "short", "na"};
    Switch rows[5];
    memcpy(rows, normal, sizeof rows);
    if (argc == 2 && strcmp(argv[1], "--fault") == 0)
        rows[2].q1 = SHORT;
    else if (argc != 1)
        return 2;

    int failed = 0;
    for (size_t i = 0; i < 5; ++i) {
        Switch s = rows[i];
        Result r = evaluate(s);
        if (r.paths < 0) {
            puts("FAIL path unknown from device evidence");
            failed = 1;
            continue;
        }
        printf("%s %s", layout[s.layout], state[s.q1]);
        if (s.layout != SINGLE)
            printf("/%s", state[s.q2]);
        printf(" LR=%d RL=%d\n", !!(r.paths & LR), !!(r.paths & RL));
        for (unsigned bit = LR; bit <= RL; bit <<= 1) {
            if (r.mismatch & bit) {
                printf("FAIL %s %s %s\n", layout[s.layout], bit == LR ? "LR" : "RL",
                       r.paths & bit ? "conducts" : "blocked");
                failed = 1;
            }
        }
    }
    if (!failed)
        puts("PASS");
    return failed;
}
#endif
