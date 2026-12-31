#ifndef RECEIVE_H
#define RECEIVE_H

#include <stdint.h>
#include <stdio.h>

enum { CAPACITY = 32 };
typedef enum { CPU1, CPU2 } Target;
typedef struct {
    Target target;
    int32_t offset;
    size_t length;
    uint8_t data[CAPACITY];
} Fragment;

extern const uint8_t expected[8];
extern const Fragment arrivals[3], gap[3];
/* The caller owns the reference and fragments. No pointer survives the call. */
int receive(Target target, const uint8_t *reference, size_t length,
            const Fragment *rows, size_t count, FILE *out);

#endif
