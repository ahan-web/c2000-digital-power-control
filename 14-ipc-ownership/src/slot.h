#ifndef SLOT_H
#define SLOT_H
#include <stdbool.h>
#include <stdint.h>

typedef enum { OFFER, COPY, ACK, POLL, RESET } Action;
typedef struct { uint32_t tick; Action action; uint32_t epoch; char id; } Event;
typedef enum {
    PUBLISH, BUSY, COPIED, RELEASE, WAITING, NEW_EPOCH,
    REVERSED, LATE, EXPIRED, BAD_TAG, UNEXPECTED, STALE, EARLY, EXHAUSTED,
    EPOCH_OVERFLOW, UNFINISHED, NO_TRAFFIC, IDLE
} Result;
typedef struct {
    uint32_t previous, start, epoch, used, deferred;
    char owner;
    unsigned polls;
    bool copied, traffic;
} Slot;

extern const Event burst[8], restart[6];
/* Start at epoch 1. Stop at the first error and check completion at EOF. */
Result process(Slot *s, Event e);
Result completion(const Slot *s);
#endif
