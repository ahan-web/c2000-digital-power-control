#include "cycle.h"
#include <assert.h>
#include <string.h>

static void check(const Event *events, int status, const char *expected)
{
    FILE *out = tmpfile();
    char line[256];
    assert(out && reconstruct(events, EVENT_COUNT, out) == status);
    rewind(out);
    assert(fgets(line, sizeof line, out) && !strcmp(line, expected));
    assert(fgetc(out) == EOF && feof(out));
    fclose(out);
}

int main(void)
{
    Event e[EVENT_COUNT];
    for (int i = 0; i < EVENT_COUNT; ++i)
        e[i] = normal[EVENT_COUNT-1-i];
    check(e, 0, "PASS channel=L generation=B age=1 slack=2 active=13 feedback=1A\n");
    e[0] = e[1];
    check(e, 1, "UNKNOWN incomplete-or-ambiguous-events\n");
    memcpy(e, normal, sizeof e);
    e[SAMPLE].tick = 4;
    check(e, 0, "PASS channel=L generation=B age=2 slack=2 active=13 feedback=1A\n");
    e[SAMPLE].tick = 1;
    check(e, 1, "FAIL first=6 reason=stale-sample age=5 slack=2\n");
    e[SAMPLE].tick = 6;
    e[WRITE].tick = 10;
    check(e, 1, "FAIL first=10 reason=deadline age=0 slack=0\n");
    e[SAMPLE].tick = 5;
    e[WRITE].tick = 11;
    e[LOAD].generation = 'A';
    e[LOAD].value = 12;
    check(e, 1, "FAIL first=10 reason=load-generation,deadline,active-compare age=1 slack=-1\n");
    e[WRITE].missing = NO_TICK;
    check(e, 1, "UNKNOWN missing=write.tick\n");
    e[WRITE] = normal[WRITE];
    for (int i = ADOPT; i < EVENT_COUNT; ++i)
        if (e[i].generation != '-')
            e[i].generation = 'A';
    e[ADOPT].value = e[REFERENCE].value = e[EFFORT].value = e[LIMIT].value = 2;
    e[WRITE].value = 12;
    check(e, 1, "FAIL first=4 reason=adopt-generation,adopt-target age=1 slack=2\n");
    e[SAMPLE].tick = 1;
    e[WRITE].tick = 11;
    e[LOAD].value = 11;
    check(e, 1, "FAIL first=4 reason=adopt-generation,adopt-target age=5 slack=-1\n");
    e[REPORT].tick = 11;
    check(e, 1, "UNKNOWN inconsistent-clock\n");
    e[FAULT].generation = 'A';
    check(e, 1, "UNKNOWN invalid-generation=fault\n");

    memcpy(e, normal, sizeof e);
    for (int i = HOST; i <= LIMIT; ++i)
        e[i].value = -e[i].value;
    e[WRITE].value = e[LOAD].value = 7;
    e[REPORT].value = -1;
    check(e, 0, "PASS channel=L generation=B age=1 slack=2 active=7 feedback=-1A\n");
    e[EFFORT].value = INT32_MIN;
    e[LIMIT].value = INT32_MAX;
    check(e, 1, "FAIL first=7 reason=arithmetic,limit age=1 slack=2\n");
    return 0;
}
