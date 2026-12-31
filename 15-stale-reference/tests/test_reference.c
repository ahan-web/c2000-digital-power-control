#include "reference.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void passing(Report r)
{
    assert(!r.gap && !r.mismatch && r.count == 4);
    for (size_t i = 0; i < 4; ++i)
        assert(r.trace[i].data.step == 'B' && r.trace[i].data.mode == CC &&
               r.trace[i].data.value == 6);
}

int main(void)
{
    Report r = replay(late, 12, REWRITE);
    assert(r.mismatch && !r.gap && r.count == 4);
    assert(r.first.tick == 6 && r.first.event == READ && r.first.data.mode == REST);
    assert(r.trace[1].data.value == 0 && r.trace[3].data.value == 6);
    passing(replay(late, 12, SNAPSHOT));
    r = replay(late, 11, REWRITE);
    assert(r.mismatch && r.first.tick == 6 && r.gap == ORDER && r.expected == LOAD);

    Row rows[12];
    memcpy(rows, late, sizeof rows);
    rows[5] = late[6];
    rows[6] = late[5];
    passing(replay(rows, 12, REWRITE));  /* Same time, adoption now wins. */
    memcpy(rows, late, 6 * sizeof *rows);
    memcpy(rows + 6, late + 7, 5 * sizeof *rows);
    passing(replay(rows, 11, REWRITE));
    passing(replay(rows, 11, SNAPSHOT));
    rows[7].hold = true;
    r = replay(rows, 11, SNAPSHOT);
    assert(!r.gap && r.mismatch && r.first.event == LOAD && r.first.tick == 7);
    rows[7].hold = false;
    rows[7].data = (Target){0, CC, 6};
    assert(replay(rows, 11, SNAPSHOT).gap == BAD_LOAD);
    rows[7].data = (Target){0};
    for (int i = 2; i <= 5; ++i) {
        rows[i].data.mode = (Mode)99;
        assert(replay(rows, 11, SNAPSHOT).gap == INCOMPLETE);
        rows[i] = late[i];
    }
    for (int i = 3; i <= 5; ++i) {
        rows[i].data = late[1].data;
        r = replay(rows, 11, SNAPSHOT);
        assert(r.mismatch && r.first.event == rows[i].event);
        rows[i] = late[i];
    }
    const Target altered[] = {{'C', CC, 6}, {'B', REST, 6}, {'B', CC, 0}};
    for (int i = 0; i < 3; ++i) {
        rows[5].data = altered[i];
        r = replay(rows, 11, SNAPSHOT);
        assert(r.mismatch && r.first.event == ADOPT);
    }
    for (int i = 2; i <= 5; ++i) rows[i].data.value = -4;
    r = replay(rows, 11, REWRITE);
    assert(!r.gap && !r.mismatch && r.trace[0].data.value == -4);
    memcpy(rows, late, 6 * sizeof *rows);
    memmove(rows + 5, rows + 6, 5 * sizeof *rows);
    r = replay(rows, 10, REWRITE);
    assert(r.gap == ORDER && r.expected == ADOPT && r.actual == READ);
    rows[2].data.step = 0;
    assert(replay(rows, 10, SNAPSHOT).gap == INCOMPLETE);
    assert(replay(NULL, 0, REWRITE).gap == ORDER);
    assert(replay(late + 6, 1, REWRITE).gap == PREMATURE);
    puts("PASS reference tests");
    return 0;
}
