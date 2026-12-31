#include "recovery.h"
#include <stdio.h>
#include <string.h>

const struct update proposal = {
    .previous = {'J','K'}, .candidate = {'M','N'},
    .allowed = {{'J','K'}, {'M','N'}}, .allowed_count = 2,
    .checks = {true, true},
    .events = {RECEIVE1, VERIFY1, RECEIVE2, VERIFY2, TRIAL, READY1, READY2, BEGIN, SEAL},
    .event_count = 9,
    .replies = {{'J','K'}, {'J','K'}, {'J','K'}, {'J','K'}, {'J','K'},
                {'J','K'}, {'J',0}, {'J','K'}, {'J','K'}, {'M','N'}},
    .claims = {{'J','K'}, {'J','K'}, {'J','K'}, {'J','K'}, {'J','K'},
               {'J','K'}, {0,0}, {'J','K'}, {'J','K'}, {'M','N'}},
    .claim_count = 10
};

static bool same(struct pair a, struct pair b)
{
    return a.first == b.first && a.second == b.second;
}

static bool complete(struct pair p)
{
    return p.first && p.second;
}

static bool compatible(const struct update *u, struct pair p)
{
    for (size_t i = 0; i < u->allowed_count; ++i)
        if (same(p, u->allowed[i]))
            return true;
    return false;
}

static const char *replay(const struct update *u, enum record *records)
{
    bool received[2] = {false}, verified[2] = {false}, ready[2] = {false};
    bool trial = false;
    enum record state = EMPTY;
    records[0] = state;
    for (size_t i = 0; i < u->event_count; ++i) {
        enum action action = u->events[i];
        if (state == SEALED)
            return "event after seal";
        if (!trial && (action == RECEIVE1 || action == RECEIVE2)) {
            int cpu = action == RECEIVE2;
            received[cpu] = true;
            verified[cpu] = false;
        } else if (!trial && (action == VERIFY1 || action == VERIFY2)) {
            int cpu = action == VERIFY2;
            if (!received[cpu] || !u->checks[cpu])
                return cpu ? "CPU2 verification unavailable" : "CPU1 verification unavailable";
            verified[cpu] = true;
        } else if (!trial && action == TRIAL) {
            if (!verified[0] || !verified[1] || !compatible(u, u->candidate))
                return "trial requires a verified compatible pair";
            trial = true;
        } else if (trial && (action == READY1 || action == READY2)) {
            ready[action == READY2] = true;
        } else if (action == BEGIN && ready[0] && ready[1] && state == EMPTY) {
            state = PARTIAL;
        } else if (action == SEAL && state == PARTIAL) {
            state = SEALED;
        } else {
            return "invalid transition";
        }
        records[i + 1] = state;
    }
    return NULL;
}

struct report audit(const struct update *u)
{
    struct report r = {0};
    if (u->allowed_count > 2 || u->event_count > MAX_EVENTS)
        return (struct report){.error = "capacity exceeded"};
    if (!complete(u->candidate) || (!!u->previous.first != !!u->previous.second))
        return (struct report){.error = "incomplete pair"};
    for (size_t i = 0; i < u->allowed_count; ++i)
        if (!complete(u->allowed[i]))
            return (struct report){.error = "incomplete pair"};
    if (complete(u->previous) && !compatible(u, u->previous))
        return (struct report){.error = "incompatible previous pair"};

    /* Check the full sequence before trusting any claim. */
    r.error = replay(u, r.records);
    if (r.error)
        return r;
    if (u->claim_count != u->event_count + 1)
        return (struct report){.error = "need one claim per reset boundary"};
    for (size_t i = 0; i < u->claim_count; ++i) {
        struct pair selected = r.records[i] == SEALED ? u->candidate : u->previous;
        if (complete(selected) && same(selected, u->replies[i]))
            r.decisions[i] = selected;
        if (!same(r.decisions[i], u->claims[i])) {
            r.error = "claim mismatch";
            r.cut = i;
            return r;
        }
    }
    return r;
}

#ifndef LAB_NO_MAIN
static void print_pair(struct pair p)
{
    if (complete(p))
        printf("%c+%c", p.first, p.second);
    else if (p.first || p.second)
        printf("incomplete");
    else
        printf("WAIT");
}

int main(int argc, char **argv)
{
    struct update u = proposal;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        u.replies[8] = u.claims[8] = u.candidate;
    else if (argc == 2 && !strcmp(argv[1], "half"))
        u.claims[2] = (struct pair){'M','K'};
    else if (argc == 2 && !strcmp(argv[1], "silent"))
        u.claims[6] = u.previous;
    else if (argc != 1)
        return 2;

    struct report r = audit(&u);
    if (r.error) {
        if (!strcmp(r.error, "claim mismatch")) {
            const char *state[] = {"empty", "partial", "sealed"};
            printf("FAIL cut=%zu record=%s expected=", r.cut, state[r.records[r.cut]]);
            print_pair(r.decisions[r.cut]);
            printf(" claimed=");
            print_pair(u.claims[r.cut]);
            putchar('\n');
        } else {
            printf("FAIL %s\n", r.error);
        }
        return 1;
    }
    printf("PASS");
    for (size_t i = 0; i < u.claim_count; ++i) {
        printf(" %zu=", i);
        print_pair(r.decisions[i]);
    }
    putchar('\n');
    return 0;
}
#endif
