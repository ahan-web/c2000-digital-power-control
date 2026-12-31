#include "slot.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Slot s = {.epoch = 1};
    assert(completion(&s) == NO_TRAFFIC);
    const Result expected[] = {PUBLISH, BUSY, WAITING, COPIED, RELEASE,
                               PUBLISH, COPIED, RELEASE};
    for (int i = 0; i < 8; ++i) {
        assert(process(&s, burst[i]) == expected[i]);
        if (i == 3) assert(s.owner == 'A' && s.copied);
        if (i == 4) assert(!s.owner && completion(&s) == UNFINISHED);
    }
    assert(completion(&s) == IDLE);
    assert(process(&s, (Event){6, OFFER, 1, 'B'}) == BAD_TAG);
    s = (Slot){.epoch = 1};
    assert(process(&s, burst[0]) == PUBLISH);
    assert(process(&s, burst[3]) == COPIED);
    Slot copied = s;
    assert(process(&s, (Event){4, ACK, 1, 'A'}) == LATE && s.owner == 'A');
    s = copied;
    assert(process(&s, (Event){4, RESET, 0, '-'}) == EXPIRED);
    s = copied;
    assert(process(&s, burst[3]) == UNEXPECTED);
    s = copied;
    assert(process(&s, burst[2]) == REVERSED);
    s = (Slot){.epoch = 1};
    assert(process(&s, burst[0]) == PUBLISH);
    Slot offered = s;
    assert(process(&s, burst[1]) == BUSY);
    assert(process(&s, burst[2]) == WAITING);
    assert(process(&s, burst[2]) == EXHAUSTED && s.owner == 'A');
    s = offered;
    assert(process(&s, burst[4]) == EARLY && s.owner == 'A');
    s = (Slot){.epoch = 1};
    const Result resets[] = {PUBLISH, COPIED, NEW_EPOCH, PUBLISH, COPIED};
    for (int i = 0; i < 5; ++i) assert(process(&s, restart[i]) == resets[i]);
    copied = s;
    assert(process(&s, restart[5]) == STALE && s.owner == 'B' && s.epoch == 2);
    s = copied;
    assert(process(&s, (Event){3, ACK, 2, 'B'}) == RELEASE && completion(&s) == IDLE);
    s = (Slot){.epoch = 1};
    assert(process(&s, (Event){0, OFFER, 1, 0}) == BAD_TAG);
    puts("PASS slot tests");
    return 0;
}
