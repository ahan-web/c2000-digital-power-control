#include "capture.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    Capture rows[33] = {0};
    memcpy(rows, normal, sizeof normal);
    Evidence e = inspect(rows, 9);
    assert(!e.issues && e.display == 0x111 && e.unseen == 4);
    assert(e.split == 0x30 && e.a == 8 && e.b == 8);
    rows[3].read_b = 0;
    rows[4].read_b = 1;
    e = inspect(rows, 9);
    assert(e.issues == BAD_PAIR && e.a == 8 && e.b == 16);
    rows[3].read_b = rows[4].read_a = 1;
    assert(inspect(rows, 9).issues == BAD_PAIR);
    rows[3] = normal[3];
    rows[4] = normal[4];
    rows[0].claim = QUIET;
    assert(inspect(rows, 9).issues == EVENT_PRESENT);
    for (unsigned i = 0; i < 9; ++i)
        rows[i].display = i % 4 == 2;
    e = inspect(rows, 9);
    assert(!e.unseen && e.issues == EVENT_PRESENT);
    rows[2].event = 0;
    assert(!inspect(rows, 9).issues);

    memcpy(rows, normal, sizeof normal);
    rows[0].claim = FROZEN;
    assert(inspect(rows, 9).issues == ADVANCED);
    for (unsigned i = 4; i <= 5; ++i) {
        rows[i].serial = 33;
        rows[i].pwm = 43;
    }
    assert(!inspect(rows, 9).issues);
    rows[2].event = 2;
    assert(inspect(rows, 9).issues == INVALID_BIT);
    rows[3].slot = 4;
    assert(inspect(rows, 9).issues == INCOMPLETE);

    for (unsigned i = 0; i < 33; ++i)
        rows[i] = (Capture){.slot = i};
    rows[31].event = 1;
    assert(inspect(rows, 32).unseen == UINT32_C(0x80000000));
    assert(inspect(rows, 33).issues == INCOMPLETE);
    assert(inspect(NULL, 0).issues == INCOMPLETE);
    assert(inspect(NULL, 1).issues == INCOMPLETE);
    puts("PASS");
}
