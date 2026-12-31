#include "trip.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void rejects(Route route, const char *reason)
{
    Trace t = replay(route);
    assert(t.problem && strcmp(t.problem, reason) == 0);
}

int main(void)
{
    Trace c = replay(routes[0]), o = replay(routes[1]);
    assert(!c.problem && c.low.first == 2 && c.low.last == 7);
    assert(c.flag.first == 2 && c.flag.last == 11);
    assert(!o.problem && o.low.first == 2 && o.low.last == 10);
    assert(o.flag.first == 2 && o.flag.last == 10);

    Route r = routes[1];
    r.force_low = 0;
    rejects(r, "flag without output action");
    assert(replay(r).low.first == -1 && replay(r).flag.last == 10);
    r = routes[0];
    r.wired = 0;
    rejects(r, "no routed event");
    assert(replay(r).flag.first == -1 && replay(r).low.first == -1);
    r = routes[0];
    r.active_high = 0;
    rejects(r, "wrong polarity or onset");
    c = replay(r);
    assert(c.low.first == 0 && c.low.last == 11 && c.flag.last == 11);
    r.active_high = 2;
    rejects(r, "invalid route bit");
    for (size_t i = 0; i < 2; ++i) {
        r = routes[i];
        r.isr = r.start;
        rejects(r, "action did not precede ISR");
        ++r.isr;
        assert(!replay(r).problem);
        r.end = r.boundary;
        rejects(r, "invalid pulse or recovery schedule");
    }
    r = routes[1];
    r.isr = r.review + 1;
    assert(!replay(r).problem);
    r.review = INT16_MAX;
    o = replay(r);
    assert(!o.problem && o.low.last == INT16_MAX - 1);
    puts("PASS");
}
