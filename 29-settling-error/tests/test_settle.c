#include "settle.h"
#include <assert.h>
#include <math.h>

int main(void)
{
    struct transition cc = {CC, 2000000, 1200000, 1200000};
    struct transition cv = {CV, 2900000, 2100000, 2100050};
    struct estimate clean = budget(cc, 1.3, 4);
    assert(!clean.flags && clean.age_us == 7 && fabs(clean.rms - 12.5) < 1e-12);
    struct estimate large = budget(cc, 0.8, 4);
    assert(fabs(large.first_uv - 800000 / exp(8)) < 1e-10);
    double mean = 800000 * (exp(-8) + exp(-16) + exp(-24) + exp(-32)) / 4;
    assert(fabs(large.bias - mean / 0.2) < 1e-10);
    assert(fabs(large.bound - (40.8125 + mean) / 0.2) < 1e-10);
    assert(large.flags == (SETTLING | BUDGET | CC_ERROR));
    assert(budget(cc, 1.0, 4).flags == SETTLING);
    cc.previous_uv = 1210000;
    struct estimate small = budget(cc, 0.8, 4);
    assert(!small.flags && fabs(large.first_uv / small.first_uv - 80) < 1e-10);

    struct estimate longer = budget(cv, 1.3, 8);
    assert(longer.flags == AGE && longer.age_us == 15);
    assert(fabs(longer.rms - 5 / sqrt(2)) < 1e-12);
    struct estimate up = budget(cv, 0.8, 4);
    cv.previous_uv = 1300000;
    struct estimate down = budget(cv, 0.8, 4);
    assert(up.flags == (SETTLING | BUDGET | EARLY_CV));
    assert(down.flags == (SETTLING | BUDGET));
    assert(fabs(up.bias + down.bias) < 1e-10 && fabs(up.bound - down.bound) < 1e-10);
    cv.previous_uv = cv.reference_uv;
    assert(budget(cv, 0, 4).flags == (SETTLING | BUDGET | EARLY_CV));
    --cv.previous_uv;
    assert(budget(cv, 0, 4).flags == (SETTLING | BUDGET));
    cv.channel = (enum channel)99;
    assert(budget(cv, 1, 4).flags == INVALID);

    cc.previous_uv = cc.target_uv;
    struct estimate flat = budget(cc, 1.3, 4);
    assert(!flat.flags && flat.bias == 0 && fabs(flat.bound - 204.0625) < 1e-12);
    cc.reference_uv += 50;
    assert(budget(cc, 1.3, 4).flags == 0);
    ++cc.reference_uv;
    assert(budget(cc, 1.3, 4).flags == CC_ERROR);
    assert(budget(cc, 1.3, 0).flags == INVALID);
    assert(budget(cc, NAN, 1).flags == INVALID);
    assert(budget(cc, 2.1, 1).flags == INVALID);
    assert(budget(cc, 2, UINT16_MAX).age_us == 131069);
    return 0;
}
