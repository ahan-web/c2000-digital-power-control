#ifndef STREAM_H
#define STREAM_H
#include <stdbool.h>
#include <stddef.h>

enum { LOG_CAP = 16 };
typedef enum { PA, PB, GO } Command;
typedef enum { TRUNCATED, NOISE, LENGTH, CHECKSUM, UNKNOWN, OVERSIZE, EMPTY } Damage;
typedef struct {
    char frame[13];
    size_t used, accepted, rejected;
    Command events[LOG_CAP];
    Damage errors[LOG_CAP];
    bool noise, full;
} Parser;

/* Zero-initialize, feed borrowed ASCII spans, then finish once at EOF. */
void feed(Parser *p, const char *chunk, size_t length);
bool finish(Parser *p);
#endif
