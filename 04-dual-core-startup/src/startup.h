#ifndef STARTUP_H
#define STARTUP_H
#include <stdint.h>
#include <stddef.h>

typedef enum { LINK, COPY, OWNER, BOOT, REGISTER, READY, ENABLE, CONSUME } Action;
typedef enum { CPU1, CPU2 } Core;
typedef enum { LOOP, HOST, PWM, PEER } Item;
typedef struct { Action action; Core core; Item item; uint32_t epoch; } Event;

/* A null result means consumption was allowed. Error strings have static lifetime. */
const char *check(const Event *events, size_t length, uint32_t expected);
#endif
