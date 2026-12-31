#include "ticks.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    Update rows[SLOTS];
    for (int i = 0; i < SLOTS; ++i)
        rows[i] = (Update){i, "XY"[i % 2], 12 * i};
    Audit a = audit(rows, SLOTS);
    assert(passed(&a) && a.channel[1].mean_us == 24);
    a = audit(rows, SLOTS-1);
    assert(!passed(&a) && a.missing[11] && !a.channel[1].bad_gaps);
    rows[4].us = 54;
    a = audit(rows, SLOTS);
    assert(!passed(&a) && a.offsets == 1 && a.channel[0].bad_gaps == 2);
    assert(a.channel[0].mean_us == 24 && a.channel[0].max_us == 30);
    rows[4].channel = 'Y';
    a = audit(rows, SLOTS);
    assert(a.invalid == 1 && a.missing[4]);
    rows[4] = rows[3];
    assert(audit(rows, SLOTS).invalid == 1);
    rows[4].slot = -1;
    assert(audit(rows, SLOTS).invalid == 1);
    rows[4].slot = SLOTS;
    assert(audit(rows, SLOTS).invalid == 1);
    Update extremes[] = {{0,'X',INT32_MIN}, {2,'X',INT32_MAX}};
    a = audit(extremes, 2);
    assert(a.channel[0].max_us == (int64_t)INT32_MAX - INT32_MIN);
    memmove(rows+4, rows+5, 7 * sizeof *rows);
    a = audit(rows, SLOTS-1);
    assert(!passed(&a) && a.missing[4] && a.channel[0].count == 5);
    assert(a.channel[0].mean_us == 30 && a.channel[0].max_us == 48);
    assert(a.channel[1].count == 6 && a.channel[1].max_us == 24);
    puts("PASS");
}
