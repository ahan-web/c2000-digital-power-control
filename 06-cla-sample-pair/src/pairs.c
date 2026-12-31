#include "pairs.h"
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

bool drained(const Replay *s)
{
    return !s->fifo[V].count && !s->fifo[I].count;
}

Decision step(Replay *s, Row row)
{
    Tag req = row.request;
    if (req.channel && req.channel != 'X' && req.channel != 'Y')
        return (Decision){.verdict = INVALID};
    Tag incoming[] = {row.voltage, row.current};
    for (unsigned i = 0; i < STREAMS; ++i)
        if (incoming[i].channel && s->fifo[i].count == CAPACITY)
            return (Decision){.verdict = FULL, .stream = i};

    Tag samples[STREAMS] = {0};
    for (unsigned i = 0; i < STREAMS; ++i) {
        Queue *q = &s->fifo[i];
        if (incoming[i].channel) {
            q->data[(q->head + q->count) % CAPACITY] = incoming[i];
            ++q->count;
        }
        /* Discard both heads even when the first validation fails. */
        if (req.channel && q->count) {
            samples[i] = q->data[q->head];
            q->head = (q->head + 1) % CAPACITY;
            --q->count;
        }
    }
    if (!req.channel)
        return (Decision){.verdict = QUEUED};
    s->requested = true;
    unsigned channel = req.channel == 'Y';
    Decision d = {.verdict = PUBLISH};
    for (unsigned i = 0; i < STREAMS; ++i) {
        Tag sample = samples[i];
        if (!sample.channel)
            d.verdict = STALLED;
        else if (sample.channel != req.channel)
            d.verdict = CHANNEL;
        else if (s->published[channel] && sample.generation <= s->last[channel])
            d.verdict = REPEATED;
        else if (sample.generation != req.generation)
            d.verdict = GENERATION;
        else if (sample.us > req.us || req.us - sample.us > 12)
            d.verdict = AGE;
        if (d.verdict != PUBLISH) {
            d.stream = i;
            return d;
        }
        d.age[i] = req.us - sample.us;
    }
    d.skew = d.age[V] > d.age[I] ? d.age[V] - d.age[I] : d.age[I] - d.age[V];
    if (d.skew > 3)
        d.verdict = SKEW;
    else {
        s->published[channel] = true;
        s->last[channel] = req.generation;
    }
    return d;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    const Row matched[] = {
        {{0}, {'X',1,100}, {0}},
        {{'X',1,109}, {0}, {'X',1,102}},
        {{'Y',1,121}, {'Y',1,111}, {'Y',1,114}}
    };
    const Row faults[] = {
        {{'X',1,109}, {'X',1,100}, {'X',1,102}},
        {{'Y',1,121}, {'Y',1,111}, {0}},
        {{'X',2,133}, {'X',2,124}, {'X',1,102}},
        {{'Y',2,145}, {'X',2,137}, {'Y',2,139}},
        {{'X',3,157}, {'X',3,146}, {'X',3,152}},
        {{'Y',3,169}, {'Y',3,155}, {'Y',3,157}}
    };
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    const Row *rows = argc == 2 ? faults : matched;
    size_t n = argc == 2 ? sizeof faults / sizeof *faults : sizeof matched / sizeof *matched;
    const char *reasons[] = {
        [STALLED]="stalled", [CHANNEL]="channel mismatch", [REPEATED]="repeated or older",
        [GENERATION]="generation mismatch", [AGE]="age out of range"
    };
    Replay state = {0};
    size_t rejected = 0;
    for (size_t i = 0; i < n; ++i) {
        Decision d = step(&state, rows[i]);
        if (d.verdict == QUEUED)
            continue;
        if (d.verdict == FULL || d.verdict == INVALID) {
            puts(d.verdict == FULL ? "FAIL FIFO full" : "FAIL invalid request");
            return 1;
        }
        printf("%c/%" PRIu32 " ", rows[i].request.channel, rows[i].request.generation);
        if (d.verdict == PUBLISH)
            printf("PUBLISH ages=%" PRIu32 ",%" PRIu32 " skew=%" PRIu32 " us\n",
                   d.age[V], d.age[I], d.skew);
        else {
            ++rejected;
            if (d.verdict == SKEW)
                printf("DROP skew=%" PRIu32 " us\n", d.skew);
            else
                printf("DROP %c %s\n", "VI"[d.stream], reasons[d.verdict]);
        }
    }
    if (!state.requested) {
        puts("FAIL empty trace");
        return 1;
    }
    if (!drained(&state)) {
        puts("DROP undrained FIFO");
        ++rejected;
    }
    printf("rejected=%zu\n", rejected);
    return rejected != 0;
}
#endif
