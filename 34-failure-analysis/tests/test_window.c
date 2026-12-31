#include "window.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void rejects(const Record *rows, size_t n, const char *reason)
{
    Finding f = first(rows, n);
    assert(f.hit == UNKNOWN && f.problem && strcmp(f.problem, reason) == 0);
}

int main(void)
{
    Finding a = first(normal[0], 4), b = first(normal[1], 4);
    assert(a.hit == CURRENT && a.slot == 2 && !a.problem);
    assert(b.hit == VOLTAGE && b.slot == 1 && !b.problem);
    Record rows[4];
    memcpy(rows, normal[0], sizeof rows);
    rows[2].in_range = 0;
    rejects(rows, 4, "sensor out of range");
    Record gap[] = {normal[0][0], normal[0][2], normal[0][3]};
    rejects(gap, 3, "gap or reorder");
    memcpy(rows, normal[0], sizeof rows);
    rows[3].source = (enum Source)2;
    rejects(rows, 4, "invalid source");
    rows[3].source = DISPLAY;
    rejects(rows, 4, "display-only evidence");
    memcpy(rows, normal[1], sizeof rows);
    rows[1].sync = 0;
    rejects(rows, 4, "clock alignment unknown");
    for (unsigned i = 0; i < 2; ++i) {
        memcpy(rows, normal[i], sizeof rows);
        for (unsigned j = 0; j < 4; ++j)
            rows[j].source = DISPLAY;
        rejects(rows, 4, "display-only evidence");
    }

    memcpy(rows, normal[1], sizeof rows);
    rows[1].current = -6;
    Finding tie = first(rows, 4);
    assert(tie.hit == TIE && tie.slot == 1);
    rows[0].current = INT32_MIN;
    a = first(rows, 4);
    assert(a.hit == CURRENT && a.slot == 0);
    rows[3].invalid_number = true;
    rejects(rows, 4, "invalid numeric field");
    rows[3] = normal[1][3];
    rows[3].gate = 2;
    rejects(rows, 4, "invalid status bit");
    rows[3] = normal[1][3];
    rows[3].final = " - ";
    rejects(rows, 4, "missing or misplaced terminal marker");
    rows[3].final = NULL;
    rejects(rows, 4, "missing or misplaced terminal marker");
    rows[3] = normal[1][3];
    rows[1].final = "STOP";
    rejects(rows, 4, "missing or misplaced terminal marker");
    rejects(normal[0], 3, "missing or misplaced terminal marker");
    rejects(NULL, 0, "no records");
    rejects(NULL, 1, "no records");
    Record quiet = {0, 1, 1, RECORD, -5, 7, 0, 0, 0, 1, 0, "STOP", false};
    assert(first(&quiet, 1).hit == NONE);
    puts("PASS");
}
