#include "recovery.h"
#include <assert.h>
#include <string.h>

static void reject(struct update u, const char *reason)
{
    struct report r = audit(&u);
    assert(r.error && !strcmp(r.error, reason));
}

int main(void)
{
    struct update u = proposal;
    struct report r = audit(&u);
    assert(!r.error);
    for (size_t i = 0; i < 8; ++i)
        assert(r.records[i] == EMPTY);
    assert(r.records[8] == PARTIAL && r.records[9] == SEALED);
    assert(!r.decisions[6].first && r.decisions[8].first == 'J' && r.decisions[9].first == 'M');
    u.claims[2] = (struct pair){'M','K'};
    reject(u, "claim mismatch");
    assert(audit(&u).cut == 2);
    u = proposal;
    u.claims[6] = u.previous;
    reject(u, "claim mismatch");
    assert(audit(&u).cut == 6);
    u.claims[6] = (struct pair){'M',0};
    reject(u, "claim mismatch");
    u = proposal;
    u.claims[8] = u.replies[8] = u.candidate;
    r = audit(&u);
    assert(r.error && r.cut == 8 && !r.decisions[8].first);
    u = proposal;
    u.replies[9] = u.previous;
    reject(u, "claim mismatch");
    u.replies[9] = (struct pair){'M',0};
    reject(u, "claim mismatch");
    u.claims[9] = (struct pair){0};
    assert(!audit(&u).error);
    u = proposal;
    u.previous = (struct pair){0};
    for (size_t i = 0; i < 9; ++i)
        u.claims[i] = (struct pair){0};
    assert(!audit(&u).error);
    u.previous.first = 'J';
    reject(u, "incomplete pair");
    u = proposal;
    u.allowed_count = 1;
    reject(u, "trial requires a verified compatible pair");
    u = proposal;
    u.checks[1] = false;
    reject(u, "CPU2 verification unavailable");
    u = proposal;
    u.checks[0] = false;
    reject(u, "CPU1 verification unavailable");
    u = proposal;
    u.previous.second = 'N';
    reject(u, "incompatible previous pair");
    u = proposal;
    u.allowed_count = 3;
    reject(u, "capacity exceeded");
    u = proposal;
    u.event_count = 8;
    u.claim_count = 9;
    assert(!audit(&u).error);
    u.events[u.event_count++] = READY1;
    u.replies[9] = u.claims[9] = u.previous;
    ++u.claim_count;
    assert(!audit(&u).error); /* Repeated readiness cannot seal the record. */
    u = proposal;
    u.events[4] = RECEIVE1;
    u.events[5] = TRIAL;
    reject(u, "trial requires a verified compatible pair");
    u = proposal;
    u.events[6] = READY1;
    reject(u, "invalid transition");
    u = proposal;
    u.events[7] = SEAL;
    reject(u, "invalid transition");
    u = proposal;
    u.claim_count--;
    reject(u, "need one claim per reset boundary");
    u.events[u.event_count++] = TRIAL;
    reject(u, "event after seal");
    u.event_count++;
    reject(u, "capacity exceeded");
    return 0;
}
