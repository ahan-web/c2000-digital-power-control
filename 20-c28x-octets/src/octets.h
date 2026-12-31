#ifndef OCTETS_H
#define OCTETS_H

#include <stdint.h>
#include <stdio.h>

typedef enum { COFF, EABI } Abi;
typedef struct {
    double amps;
    uint16_t tag;
    uint8_t golden[6];
    size_t sent_octets;
    Abi abi;
    size_t tag_offset;
} Vector;

extern const Vector vectors[3];
/* Return the tag offset in the caller's 10-octet scratch record. */
size_t pack_probe(uint8_t record[static 10], float current, uint16_t tag, Abi abi);
int check_vector(const Vector *v, FILE *out);

#endif
