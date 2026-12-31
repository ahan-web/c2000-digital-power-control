#ifndef VOLTAGE_H
#define VOLTAGE_H

#include <stdint.h>

enum decision { AGREE, EARLY_CV, LATE_CV, TAP_RANGE, COMMON_RANGE, OUTPUT_RANGE, ADC_RANGE };
struct observation {
    double common_mv, feedback_mv; /* Feedback is unavailable outside the windows. */
    enum decision decision;
};
struct observation observe(int32_t plus_mv, int32_t minus_mv, int32_t current_ma,
                           uint16_t lead_mohm);
int first_failure(const struct observation *samples, int count);

#endif
