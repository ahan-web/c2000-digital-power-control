#include "voltage.h"
#include <assert.h>
#include <math.h>

int main(void)
{
    struct observation clean[] = {
        observe(5200, 1200, 1000, 0), observe(7400, 3400, 1000, 0),
        observe(7700, 3600, 2000, 0), observe(7950, 3750, 0, 0)
    };
    assert(first_failure(clean, 4) == -1);
    assert(clean[0].feedback_mv == 4000 && clean[1].feedback_mv == 4000);
    assert(clean[2].feedback_mv == 4100 && clean[3].feedback_mv == 4200);
    struct observation lifted[] = {
        observe(5900, 1900, 1000, 0), observe(8100, 4100, 1000, 0),
        observe(8400, 4300, 2000, 0), observe(8650, 4450, 0, 0)
    };
    assert(first_failure(lifted, 4) == 1);
    for (int i = 1; i < 4; ++i)
        assert(lifted[i].decision == TAP_RANGE && isnan(lifted[i].feedback_mv));
    struct observation readings[] = {
        observe(5200, 1200, 1000, 60), observe(7400, 3400, 1000, 60),
        observe(7700, 3600, 2000, 60), observe(7950, 3750, 0, 60)
    };
    assert(readings[0].feedback_mv == 4060 && readings[1].feedback_mv == 4060);
    assert(readings[0].common_mv == 3230 && readings[1].common_mv == 5430);
    assert(readings[2].feedback_mv == 4220 && readings[2].decision == EARLY_CV);
    assert(readings[3].decision == AGREE && first_failure(readings, 4) == 2);
    readings[1] = lifted[1];
    assert(first_failure(readings, 4) == 1);
    readings[1] = clean[1];
    readings[2] = observe(7700, 3600, 2000, 49);
    assert(first_failure(readings, 4) == -1);
    assert(observe(7700, 3600, 2000, 50).decision == EARLY_CV);
    assert(observe(7800, 3600, -1000, 50).decision == LATE_CV);
    assert(observe(7900, 4300, 0, 0).decision == COMMON_RANGE);
    assert(observe(7000, 1500, 0, 0).decision == OUTPUT_RANGE);
    assert(observe(7100, 2000, 0, 0).decision == ADC_RANGE);
    assert(observe(6200, 1000, 0, 0).decision == ADC_RANGE);
    assert(observe(2000, 0, 0, 0).decision == AGREE);
    assert(observe(8000, 4000, 0, 0).decision == AGREE);
    assert(observe(1200, 1800, 0, 0).decision == AGREE);
    assert(observe(6000, 1000, 0, 0).decision == AGREE);
    assert(observe(INT32_MAX, INT32_MIN, INT32_MAX, UINT16_MAX).decision == TAP_RANGE);
    return 0;
}
