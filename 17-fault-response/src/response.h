#ifndef RESPONSE_H
#define RESPONSE_H

#include <stdio.h>
#include <stdint.h>

typedef enum { NONE, START, PAUSE, RESUME, FINISH, RESET } Request;
typedef enum { IDLE, RUN, PAUSED, LOCKED } Phase;
typedef enum { CLEAR, CURRENT, SILENCE } Cause;
typedef struct {
    uint16_t tick;
    Request request;
    uint16_t beat, oc;
    Phase phase;
    Cause cause;
    uint16_t permit;
} Observation;

extern const Observation sequence[14];
int replay(const Observation *rows, size_t count, FILE *out);

#endif
