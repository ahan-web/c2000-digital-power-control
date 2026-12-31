#ifndef REFERENCE_H
#define REFERENCE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum { END, WAIT, REQUEST, ACCEPT, RECEIVE, ADOPT, READ, LOAD,
               REPAIR, DELAYED, EOF_EVENT } Event;
typedef enum { NONE, CC, REST } Mode;
typedef enum { REWRITE, SNAPSHOT } Policy;
typedef struct { char step; Mode mode; int32_t value; } Target;
typedef struct { uint32_t tick; Event event; Target data; bool hold; } Row;
typedef enum { COMPLETE, ORDER, REVERSED, PREMATURE, INCOMPLETE, BAD_LOAD } Gap;
typedef struct {
    Row trace[4], first;
    size_t count;
    bool mismatch;
    Gap gap;
    Event expected, actual;
} Report;

extern const Row late[12];
Report replay(const Row *rows, size_t count, Policy policy);
#endif
