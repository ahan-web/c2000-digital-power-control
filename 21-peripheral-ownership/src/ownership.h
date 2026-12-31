#ifndef OWNERSHIP_H
#define OWNERSHIP_H

#include <stdio.h>

typedef enum { SAMPLE, NET } Resource;
typedef enum { CPU1, CPU2, CM } Actor;
typedef enum { BOOT, PINS, CLOCK, BUFFER, VECTOR, INIT, ACCESS, IRQ } Action;
typedef struct { Resource resource; Actor actor; Action action; } Event;

extern const Event ready[16], race[19];
int review(const Event *rows, size_t count, FILE *out);

#endif
