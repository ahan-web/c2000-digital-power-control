#ifndef SHUNT_H
#define SHUNT_H

#include <stdint.h>

enum injection { CLEAN, REVERSE, OFFSET, OVERDRIVE };
enum verdict { OK, RAIL, POLARITY, ZERO_OFFSET, MAGNITUDE, INVALID };
struct reading {
    enum verdict result;
    uint16_t code;
    double feedback_a; /* Unavailable on RAIL or INVALID. */
};
enum verdict assess(double reference_a, double feedback_a);
uint16_t nearest_code(double counts); /* Saturate a finite 12-bit code estimate. */
struct reading sample(double reference_a, enum injection fault);

#endif
