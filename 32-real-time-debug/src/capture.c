#include "capture.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

const Capture normal[9] = {
    {0, 1, 20, 30, 40, 0, 1, 0, 0, OBSERVE},
    {1, 2, 21, 31, 41, 0, 0, 0, 0, OBSERVE},
    {2, 3, 22, 32, 42, 1, 0, 0, 0, OBSERVE},
    {3, 4, 23, 33, 43, 0, 0, 1, 1, PAIR},
    {4, 4, 23, 34, 44, 0, 1, 0, 0, OBSERVE},
    {5, 4, 23, 35, 45, 0, 0, 0, 0, OBSERVE},
    {6, 5, 24, 36, 46, 0, 0, 0, 0, OBSERVE},
    {7, 6, 25, 37, 47, 0, 0, 0, 0, OBSERVE},
    {8, 7, 26, 38, 48, 0, 1, 0, 0, OBSERVE}
};

Evidence inspect(const Capture *rows, size_t count)
{
    if (!rows || !count || count > 32)
        return (Evidence){.issues = INCOMPLETE};
    for (size_t i = 0; i < count; ++i)
        if (rows[i].slot != i)
            return (Evidence){.issues = INCOMPLETE};

    Evidence e = {0};
    bool quiet = false, frozen = false, pair = false;
    uint32_t events = 0;
    for (size_t i = 0; i < count; ++i) {
        Capture r = rows[i];
        if (r.event > 1 || r.display > 1 || r.read_a > 1 || r.read_b > 1)
            return (Evidence){.issues = INVALID_BIT};
        uint32_t bit = UINT32_C(1) << i;
        if (r.event)
            events |= bit;
        if (r.display)
            e.display |= bit;
        if (r.read_a)
            e.a |= bit;
        if (r.read_b)
            e.b |= bit;
        if (i > 0) {
            Capture prev = rows[i - 1];
            if (r.foreground == prev.foreground &&
                (r.timer != prev.timer || r.serial != prev.serial || r.pwm != prev.pwm))
                e.split |= bit;
        }
        switch (r.claim) {
        case OBSERVE: break;
        case QUIET: quiet = true; break;
        case FROZEN: frozen = true; break;
        case PAIR: pair = true; break;
        default: e.issues |= UNKNOWN_CLAIM; break;
        }
    }
    e.unseen = events & ~e.display;
    if (quiet && events)
        e.issues |= EVENT_PRESENT;
    if (frozen && e.split)
        e.issues |= ADVANCED;
    /* Clearing the lowest set bit must leave no other read. */
    if (pair && (!e.a || e.a != e.b || (e.a & (e.a - 1))))
        e.issues |= BAD_PAIR;
    return e;
}

#ifndef LAB_NO_MAIN
static void slots(uint32_t mask)
{
    const char *sep = "";
    for (unsigned i = 0; i < 32; ++i) {
        if (mask & (UINT32_C(1) << i)) {
            printf("%s%u", sep, i);
            sep = ",";
        }
    }
}

int main(int argc, char **argv)
{
    Capture rows[9];
    memcpy(rows, normal, sizeof rows);
    if (argc == 2 && strcmp(argv[1], "--fault") == 0) {
        rows[3].read_b = 0;
        rows[4].read_b = 1;
    } else if (argc != 1) {
        return 2;
    }
    Evidence e = inspect(rows, 9);
    printf("display=[");
    slots(e.display);
    printf("] unseen=[");
    slots(e.unseen);
    printf("] split=");
    slots(e.split);
    printf(" reads=[");
    slots(e.a);
    printf("]/[");
    slots(e.b);
    puts("]");
    if (e.issues & BAD_PAIR)
        puts("FAIL pair requires exactly one read of each field at the same slot");
    else
        puts(e.issues ? "FAIL capture review" : "PASS");
    return e.issues != 0;
}
#endif
