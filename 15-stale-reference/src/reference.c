#include "reference.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

const Row late[12] = {
    {0, END,     {'A', CC, 3}, false},
    {1, WAIT,    {'A', REST, 0}, false},
    {2, REQUEST, {'B', CC, 6}, false},
    {3, ACCEPT,  {'B', CC, 6}, false},
    {4, RECEIVE, {'B', CC, 6}, false},
    {5, ADOPT,   {'B', CC, 6}, false},
    {5, DELAYED, {'A', REST, 0}, false},
    {6, READ,    {0}, false},
    {7, LOAD,    {0}, false},
    {8, REPAIR,  {0}, false},
    {9, READ,    {0}, false},
    {10, LOAD,   {0}, false}
};

static bool equal(Target a, Target b)
{
    return a.step == b.step && a.mode == b.mode && a.value == b.value;
}

Report replay(const Row *rows, size_t count, Policy policy)
{
    const Event sequence[] = {END, WAIT, REQUEST, ACCEPT, RECEIVE, ADOPT,
                              READ, LOAD, REPAIR, READ, LOAD, EOF_EVENT};
    size_t pos = 0;
    uint32_t previous = 0;
    Target active = {0}, shadow = {0}, wanted = {0}, procedure = {0}, shared = {0};
    Report r = {0};
    for (size_t i = 0; i < count; ++i) {
        Row row = rows[i];
        Event e = row.event;
        r.actual = e;
        r.expected = sequence[pos];
        if (row.tick < previous) { r.gap = REVERSED; return r; }
        previous = row.tick;
        if (e == DELAYED) {
            if (!wanted.step) { r.gap = PREMATURE; return r; }
        } else {
            if (e == EOF_EVENT || e != sequence[pos]) { r.gap = ORDER; return r; }
            ++pos;
        }
        if ((e <= ADOPT || e == DELAYED) &&
            (!row.data.step || row.data.step == '-' ||
             (row.data.mode != CC && row.data.mode != REST))) {
            r.gap = INCOMPLETE;
            return r;
        }
        if (e == LOAD && (row.data.step || row.data.mode != NONE || row.data.value)) {
            r.gap = BAD_LOAD;
            return r;
        }
        switch (e) {
        case END: case WAIT:
            active = shared = row.data;
            continue;
        case REQUEST:
            wanted = row.data;
            continue;
        case ACCEPT: case RECEIVE:
            break;
        case ADOPT:
            procedure = shared = row.data;
            break;
        case DELAYED:
            if (policy == REWRITE) shared = row.data;
            continue;
        case REPAIR:
            if (policy == REWRITE) shared = procedure;
            continue;
        case READ:
            row.data = shadow = shared;
            break;
        case LOAD:
            if (!row.hold) active = shadow;
            row.data = active;
            break;
        case EOF_EVENT:
            break;
        }
        /* The required sequence admits exactly two reads and two loads. */
        if (e == READ || e == LOAD) r.trace[r.count++] = row;
        if (!r.mismatch && !equal(row.data, wanted)) {
            r.first = row;
            r.mismatch = true;
        }
    }
    r.expected = sequence[pos];
    r.actual = EOF_EVENT;
    if (r.expected != EOF_EVENT) r.gap = ORDER;
    return r;
}

#ifndef LAB_NO_MAIN
static void show(Row row)
{
    const char *labels[] = {"end", "wait", "request", "accept", "receive",
                            "procedure", "read", "load"};
    printf("t=%" PRIu32 " %s=%c/%s/%" PRId32 "\n", row.tick, labels[row.event],
           row.data.step, row.data.mode == REST ? "REST" : "CC", row.data.value);
}

int main(int argc, char **argv)
{
    bool fault = argc == 2 && !strcmp(argv[1], "--fault");
    if (argc != 1 && !fault) return 2;
    Report r = replay(late, 12, fault ? REWRITE : SNAPSHOT);
    for (size_t i = 0; i < r.count; ++i) show(r.trace[i]);
    if (r.mismatch) {
        printf("FAIL first mismatch ");
        show(r.first);
    }
    if (r.gap) puts("FAIL incomplete evidence");
    if (r.gap || r.mismatch) return 1;
    puts("PASS both ticks agree");
    return 0;
}
#endif
