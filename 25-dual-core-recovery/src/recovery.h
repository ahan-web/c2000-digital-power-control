#ifndef RECOVERY_H
#define RECOVERY_H

#include <stdbool.h>
#include <stddef.h>

enum action { RECEIVE1, RECEIVE2, VERIFY1, VERIFY2, TRIAL, READY1, READY2, BEGIN, SEAL };
enum record { EMPTY, PARTIAL, SEALED };
enum { MAX_EVENTS = 10 };

struct pair { char first, second; }; /* Zero indicates a missing identity. */
struct update {
    struct pair previous, candidate, allowed[2];
    size_t allowed_count;
    bool checks[2];
    enum action events[MAX_EVENTS];
    size_t event_count;
    struct pair replies[MAX_EVENTS + 1], claims[MAX_EVENTS + 1];
    size_t claim_count;
};
struct report {
    enum record records[MAX_EVENTS + 1];
    struct pair decisions[MAX_EVENTS + 1]; /* {0, 0} means WAIT. */
    const char *error;
    size_t cut;
};
extern const struct update proposal;
struct report audit(const struct update *u);

#endif
