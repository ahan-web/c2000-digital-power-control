#ifndef TAKEOVER_H
#define TAKEOVER_H
#include <stdbool.h>
#include <stdint.h>

typedef enum { NORMAL, REVERSE, STALE, COLD } Fault;
typedef struct {
    uint16_t step;
    int16_t direction, target_mv, sense_mv, cc_ma;
    bool expect_cv;
    int16_t expected_ma;
} Sample;
typedef struct {
    uint16_t step;
    bool seen, cv;
    int32_t x_ua;
} Controller;
typedef struct { bool event; int32_t ref_ua; } Selection;

extern const Sample steps[12];
bool select_ref(Controller *state, Sample in, Fault fault, Selection *result);
#endif
