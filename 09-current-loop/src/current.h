#ifndef CURRENT_H
#define CURRENT_H
#include <stdbool.h>

typedef struct { double ref_a, measured_a, terminal_v, expected_v; } Sample;
typedef struct { double x_v, residual_v; } Loop;
typedef struct { double ip_v, pi_v, raw_v, limited_v, duty; } Output;
typedef struct { double cycles, phase_deg, delayed_deg; } Margin;

extern const Sample step[7];
Output update(Loop *s, Sample in, bool reverse);
void plant(bool pi, double y[5]);
Margin margins(void);
#endif
