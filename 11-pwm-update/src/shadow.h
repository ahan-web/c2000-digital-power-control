#ifndef SHADOW_H
#define SHADOW_H
#include <stdint.h>

typedef struct {
    uint16_t sys_mhz, module_div, hsp_div, clk_div, tbprd;
    int32_t bus_mv, command_mv;
    uint32_t write_ns[2];
} Pair;
typedef enum { PAIRED, SPLIT, CLOCK, TIME_BASE, MODULE, LINK, EDGE, TIE } Status;
typedef struct {
    uint32_t count[2];
    /* Times in ns multiplied by sys_mhz, including fractional boundaries. */
    uint64_t period, load[2];
} Schedule;

Status schedule(Pair in, Schedule *out);
#endif
