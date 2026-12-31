#include "cycle.h"
#include <inttypes.h>
#include <string.h>

const Event normal[EVENT_COUNT] = {
    {HOST,       0, 'L', 'B',  3, COMPLETE},
    {RECEIVE,    2, 'L', 'B',  3, COMPLETE},
    {ADOPT,      4, 'L', 'B',  3, COMPLETE},
    {SAMPLE,     5, 'L', '-',  1, COMPLETE},
    {REFERENCE,  6, 'L', 'B',  3, COMPLETE},
    {FAULT,      6, 'L', '-',  0, COMPLETE},
    {EFFORT,     7, 'L', 'B',  4, COMPLETE},
    {LIMIT,      7, 'L', 'B',  3, COMPLETE},
    {WRITE,      8, 'L', 'B', 13, COMPLETE},
    {LOAD,      10, 'L', 'B', 13, COMPLETE},
    {REPORT,    12, 'L', 'B',  1, COMPLETE}
};

static const char *const names[] = {
    "host", "receive", "adopt", "sample", "reference", "fault",
    "effort", "limit", "write", "load", "report"
};

typedef struct {
    int32_t tick;
    size_t count;
    /* Each event has at most two identity checks and two local checks. */
    struct { const char *prefix, *reason; } issues[4 * EVENT_COUNT];
} First;

static void note(First *first, Event event, const char *prefix, const char *reason)
{
    if (first->count && event.tick > first->tick)
        return;
    if (event.tick < first->tick)
        first->count = 0;
    first->tick = event.tick;
    first->issues[first->count].prefix = prefix;
    first->issues[first->count++].reason = reason;
}

int reconstruct(const Event *rows, size_t count, FILE *out)
{
    Event e[EVENT_COUNT];
    int seen[EVENT_COUNT] = {0};
    if (count != EVENT_COUNT) {
        fputs("UNKNOWN incomplete-or-ambiguous-events\n", out);
        return 1;
    }
    for (size_t i = 0; i < count; ++i) {
        Kind k = rows[i].kind;
        if ((unsigned)k >= EVENT_COUNT || seen[k]) {
            fputs("UNKNOWN incomplete-or-ambiguous-events\n", out);
            return 1;
        }
        seen[k] = 1;
        e[k] = rows[i];
    }
    int64_t t[EVENT_COUNT], v[EVENT_COUNT];
    for (int k = 0; k < EVENT_COUNT; ++k) {
        static const char *const fields[] = {"", "tick", "channel", "generation", "value"};
        Missing m = e[k].missing;
        if (m != COMPLETE) {
            fprintf(out, "UNKNOWN missing=%s.%s\n", names[k],
                    (unsigned)m <= NO_VALUE ? fields[m] : "field");
            return 1;
        }
        if ((e[k].generation == '-') != (k == SAMPLE || k == FAULT)) {
            fprintf(out, "UNKNOWN invalid-generation=%s\n", names[k]);
            return 1;
        }
        t[k] = e[k].tick;
        v[k] = e[k].value;
    }
    if (!(t[HOST] < t[RECEIVE] && t[RECEIVE] < t[ADOPT] && t[ADOPT] < t[REFERENCE] &&
          t[SAMPLE] <= t[REFERENCE] && t[FAULT] == t[REFERENCE] &&
          t[REFERENCE] < t[EFFORT] && t[LIMIT] == t[EFFORT] &&
          t[EFFORT] < t[WRITE] && t[EFFORT] < t[LOAD] &&
          t[REPORT] > t[WRITE] && t[REPORT] > t[LOAD])) {
        fputs("UNKNOWN inconsistent-clock\n", out);
        return 1;
    }

    First first = {0};
    for (int k = 0; k < EVENT_COUNT; ++k) {
        if (e[k].channel != e[HOST].channel)
            note(&first, e[k], names[k], "-channel");
        if (k != SAMPLE && k != FAULT && e[k].generation != e[HOST].generation)
            note(&first, e[k], names[k], "-generation");
    }
    const Kind targets[] = {RECEIVE, ADOPT, REFERENCE};
    for (size_t i = 0; i < sizeof targets / sizeof *targets; ++i) {
        Kind k = targets[i];
        if (v[k] != v[HOST])
            note(&first, e[k], names[k], "-target");
    }
    int64_t age = t[REFERENCE] - t[SAMPLE], slack = t[LOAD] - t[WRITE];
    int64_t clipped = v[EFFORT] < -3 ? -3 : v[EFFORT] > 3 ? 3 : v[EFFORT];
    int64_t compare = 10 + v[LIMIT];
    if (age > 2)
        note(&first, e[REFERENCE], "", "stale-sample");
    if (v[FAULT] != 0)
        note(&first, e[FAULT], "", "fault-in-run");
    if (v[EFFORT] != 2 * (v[REFERENCE] - v[SAMPLE]))
        note(&first, e[EFFORT], "", "arithmetic");
    if (v[LIMIT] != clipped)
        note(&first, e[LIMIT], "", "limit");
    if (v[WRITE] != compare)
        note(&first, e[WRITE], "", "compare");
    if (slack <= 0)
        note(&first, e[LOAD], "", "deadline");
    if (v[LOAD] != compare)
        note(&first, e[LOAD], "", "active-compare");
    if (v[REPORT] != v[SAMPLE])
        note(&first, e[REPORT], "", "report-feedback");

    if (first.count) {
        fprintf(out, "FAIL first=%" PRId32 " reason=", first.tick);
        for (size_t i = 0; i < first.count; ++i)
            fprintf(out, "%s%s%s", i ? "," : "", first.issues[i].prefix, first.issues[i].reason);
        fprintf(out, " age=%" PRId64 " slack=%" PRId64 "\n", age, slack);
        return 1;
    }
    fprintf(out, "PASS channel=%c generation=%c age=%" PRId64 " slack=%" PRId64
            " active=%" PRId64 " feedback=%" PRId64 "A\n", e[HOST].channel,
            e[HOST].generation, age, slack, v[LOAD], v[REPORT]);
    return 0;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Event e[EVENT_COUNT];
    memcpy(e, normal, sizeof e);
    if (argc == 2 && !strcmp(argv[1], "--fault")) {
        e[WRITE].tick = 11;
        e[LOAD].generation = 'A';
        e[LOAD].value = 12;
    } else if (argc != 1) {
        return 2;
    }
    return reconstruct(e, EVENT_COUNT, stdout);
}
#endif
