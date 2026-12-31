#include "timeline.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

Timing inspect(const Stamp *rows, size_t length)
{
    Timing invalid = {.issues = INVALID};
    if (!rows || length != COUNT)
        return invalid;
    bool seen[COUNT] = {false};
    int32_t t[COUNT] = {0};
    Timing result = {0};
    for (size_t i = 0; i < length; ++i) {
        Event e = rows[i].event;
        if ((unsigned)e >= COUNT || seen[e])
            return invalid;
        seen[e] = true;
        t[e] = rows[i].tick;
        /* Stable insertion keeps input order at ties. */
        size_t j = i;
        while (j && t[result.order[j-1]] > t[e]) {
            result.order[j] = result.order[j-1];
            --j;
        }
        result.order[j] = e;
    }
    if (!(t[TRIGGER] < t[HOLD] && t[HOLD] < t[READY] &&
          t[HOLD] <= t[ENTRY] && t[ENTRY] <= t[READ] && t[READ] < t[WRITE] &&
          t[TRIGGER] < t[LOAD] && t[LOAD] < t[EDGE]))
        return invalid;

    result.slack = (int64_t)t[READ] - t[READY];
    result.margin = (int64_t)t[LOAD] - t[WRITE];
    if (result.slack < 0)
        result.issues |= EARLY;
    if (result.margin <= 0)
        result.issues |= LATE;
    return result;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    const char *names[] = {"trigger","hold","ready","entry","read","write","load","edge"};
    Stamp rows[] = {{LOAD,30}, {HOLD,8}, {WRITE,24}, {READY,14},
                    {TRIGGER,4}, {EDGE,36}, {ENTRY,10}, {READ,15}};
    if (argc == 2 && !strcmp(argv[1], "--fault")) {
        rows[7].tick = 12;
        rows[2].tick = 22;
    } else if (argc == 2 && !strcmp(argv[1], "--late"))
        rows[2].tick = 30;
    else if (argc != 1)
        return 2;

    Timing r = inspect(rows, sizeof rows / sizeof *rows);
    if (r.issues == INVALID) {
        puts("FAIL invalid timeline");
        return 1;
    }
    for (int i = 0; i < COUNT; ++i)
        printf("%s%c", names[r.order[i]], i == COUNT-1 ? '\n' : ' ');
    printf("read-ready=%+" PRId64 " load-write=%+" PRId64 " ticks\n", r.slack, r.margin);
    if (r.issues == (EARLY | LATE))
        puts("FAIL early read, missed deadline");
    else if (r.issues)
        puts(r.issues == EARLY ? "FAIL early read" : "FAIL missed deadline");
    else
        puts("PASS");
    return r.issues != 0;
}
#endif
