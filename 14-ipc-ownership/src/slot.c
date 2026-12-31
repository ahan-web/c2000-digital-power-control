#include "slot.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

const Event burst[8] = {
    {0, OFFER, 1, 'A'}, {0, OFFER, 1, 'B'}, {1, POLL, 1, 'A'}, {2, COPY, 1, 'A'},
    {3, ACK, 1, 'A'}, {3, OFFER, 1, 'B'}, {4, COPY, 1, 'B'}, {5, ACK, 1, 'B'}
};
const Event restart[6] = {
    {0, OFFER, 1, 'B'}, {1, COPY, 1, 'B'}, {2, RESET, 0, '-'},
    {2, OFFER, 2, 'B'}, {3, COPY, 2, 'B'}, {3, ACK, 1, 'B'}
};

Result process(Slot *s, Event e)
{
    if (e.tick < s->previous) return REVERSED;
    s->previous = e.tick;
    bool match = s->owner && e.id == s->owner && e.epoch == s->epoch;
    if (s->owner && e.tick - s->start > 3)
        return match && e.action == ACK ? LATE : EXPIRED;
    switch (e.action) {
    case RESET:
        if (s->epoch == UINT32_MAX) return EPOCH_OVERFLOW;
        *s = (Slot){.previous = e.tick, .epoch = s->epoch + 1, .traffic = s->traffic};
        return NEW_EPOCH;
    case OFFER: {
        const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        const char *letter = strchr(alphabet, e.id);
        if (e.epoch != s->epoch || !letter || !e.id) return BAD_TAG;
        uint32_t bit = UINT32_C(1) << (letter - alphabet);
        if (s->used & bit) return BAD_TAG;
        if (s->owner) {
            s->deferred |= bit;
            return BUSY;
        }
        s->deferred &= ~bit;
        s->used |= bit;
        s->traffic = true;
        s->owner = e.id;
        s->start = e.tick;
        s->polls = 0;
        s->copied = false;
        return PUBLISH;
    }
    case COPY:
        if (!match || s->copied) return UNEXPECTED;
        s->copied = true;
        return COPIED;
    case ACK:
        if (!match) return STALE;
        if (!s->copied) return EARLY;
        s->owner = 0;
        return RELEASE;
    case POLL:
        if (!match) return UNEXPECTED;
        return ++s->polls >= 2 ? EXHAUSTED : WAITING;
    }
    return UNEXPECTED;
}

Result completion(const Slot *s)
{
    if (s->owner || s->deferred) return UNFINISHED;
    return s->traffic ? IDLE : NO_TRAFFIC;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    bool fault = argc == 2 && !strcmp(argv[1], "--fault");
    if (argc != 1 && !fault) return 2;
    const Event *rows = fault ? restart : burst;
    const char *verbs[] = {"publish", "busy", "copy", "release"};
    Slot slot = {.epoch = 1};
    for (int i = 0; i < (fault ? 6 : 8); ++i) {
        Event e = rows[i];
        Result r = process(&slot, e);
        if (r <= RELEASE)
            printf("%s %" PRIu32 ".%c\n", verbs[r], e.epoch, e.id);
        else if (r == NEW_EPOCH) printf("epoch=%" PRIu32 "\n", slot.epoch);
        else if (r != WAITING) {
            if (r == STALE)
                printf("FAIL stale ACK %" PRIu32 ".%c slot=%" PRIu32 ".%c\n",
                       e.epoch, e.id, slot.epoch, slot.owner);
            else puts("FAIL invalid transfer");
            return 1;
        }
    }
    bool ok = completion(&slot) == IDLE;
    puts(ok ? "PASS idle" : "FAIL incomplete traffic");
    return !ok;
}
#endif
