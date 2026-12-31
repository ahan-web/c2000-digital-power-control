#include "placement.h"
#include <assert.h>
#include <string.h>

static void reject(struct trace t, const char *reason)
{
    const char *error = audit(&t);
    assert(error && !strcmp(error, reason));
}

int main(void)
{
    struct trace t = example;
    assert(!audit(&t));
    t.claimed = DEBUG;
    reject(t, "claim names an inactive build");
    t = example;
    t.section = ALL;
    reject(t, "samples cannot establish whole-image execution");
    t = example;
    t.section = ENTRY;
    t.memory = FLASH;
    t.pc = 802;
    assert(!audit(&t));
    t.events[1].length--;
    reject(t, "incomplete or misdirected copy"); /* Check events after a hit. */
    t = example;
    t.events[1].source++;
    reject(t, "incomplete or misdirected copy");
    t = example;
    t.events[1].destination++;
    reject(t, "incomplete or misdirected copy");
    t = example;
    t.events[1] = example.events[2];
    t.events[2] = example.events[1];
    reject(t, "sample before copy");
    t = example;
    t.maps[MIXED][HELPER].run = 125;
    reject(t, "ambiguous run range");
    t = example;
    t.memory = FLASH;
    reject(t, "no matching sample for claim");
    t = example;
    t.pc = 125;
    reject(t, "no matching sample for claim");
    t.pc = t.events[2].pc = 120;
    assert(!audit(&t));
    t.pc = t.events[2].pc = 131;
    assert(!audit(&t));
    t.pc = t.events[2].pc = 132;
    reject(t, "outside run ranges");
    t.pc = t.events[2].pc = 846;
    reject(t, "outside run ranges");
    t.maps[MIXED][LOOP].run = t.events[1].destination = UINT32_MAX - 11;
    t.pc = t.events[2].pc = UINT32_MAX;
    assert(!audit(&t));
    ++t.maps[MIXED][LOOP].run;
    reject(t, "mapping exceeds slot space");
    t = example;
    t.maps[MIXED][LOOP].load = UINT32_MAX;
    reject(t, "mapping exceeds slot space");
    t = example;
    t.selected = t.claimed = DEBUG;
    t.events[0] = t.events[2];
    t.count = 1;
    assert(!audit(&t));
    t.events[1].section = HELPER;
    t.count = 2;
    reject(t, "incomplete or misdirected copy");
    t.count = 5;
    reject(t, "trace too long");
    return 0;
}
