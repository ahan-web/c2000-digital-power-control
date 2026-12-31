#ifndef SETTLE_H
#define SETTLE_H

#include <stdint.h>

enum channel { CC, CV };
enum flag { SETTLING = 1, BUDGET = 2, AGE = 4, EARLY_CV = 8, CC_ERROR = 16, INVALID = 32 };
struct transition {
    enum channel channel;
    int32_t previous_uv, target_uv, reference_uv;
};
struct estimate {
    double first_uv;
    double bias, bound, rms; /* CC in microamps, CV in terminal microvolts. */
    uint32_t age_us;
    unsigned flags;
};
struct estimate budget(struct transition step, double acquisition_us, uint16_t count);

#endif
