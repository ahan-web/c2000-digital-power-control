#ifndef PLACEMENT_H
#define PLACEMENT_H

#include <stddef.h>
#include <stdint.h>

enum build { MIXED, DEBUG };
enum section { ENTRY, LOOP, HELPER, ALL };
enum region { FLASH, RAM };
struct mapping {
    uint32_t load, run, length;
    enum region memory;
};
struct event {
    enum { SAMPLE, COPY } kind;
    uint32_t pc;
    enum section section;
    uint32_t source, destination, length;
};
struct trace {
    enum build selected, claimed;
    struct mapping maps[2][ALL]; /* A zero length denotes an absent section. */
    struct event events[4];
    size_t count;
    enum section section;
    enum region memory;
    uint32_t pc;
};
extern const struct trace example;
const char *audit(const struct trace *trace); /* NULL on success. */

#endif
