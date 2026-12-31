#include "shunt.h"
#include <assert.h>
#include <math.h>

int main(void)
{
    const double inputs[] = {0, 4, -4, 1.237, -0.013};
    const int codes[][5] = {
        {2048, 2848, 1248, 2295, 2045},
        {2048, 1248, 2848, 1801, 2051},
        {2056, 2856, 1256, 2303, 2053},
        {2048, 4095, 0, 2790, 2040}
    };
    const enum verdict results[][5] = {
        {OK, OK, OK, OK, OK},
        {OK, POLARITY, POLARITY, POLARITY, POLARITY},
        {ZERO_OFFSET, MAGNITUDE, MAGNITUDE, MAGNITUDE, POLARITY},
        {OK, RAIL, RAIL, MAGNITUDE, MAGNITUDE}
    };
    for (enum injection f = CLEAN; f <= OVERDRIVE; ++f) {
        for (int i = 0; i < 5; ++i) {
            struct reading r = sample(inputs[i], f);
            assert(r.result == results[f][i] && r.code == codes[f][i]);
            if (r.result == RAIL)
                assert(isnan(r.feedback_a));
            else
                assert(fabs(r.feedback_a - (codes[f][i] - 2048) * 0.005) < 1e-12);
        }
    }
    assert(assess(1, 1.0025) == OK && assess(1, 1.00251) == MAGNITUDE);
    assert(assess(0.0025, 0) == OK && assess(-0.00251, 0) == POLARITY);
    assert(nearest_code(2048.5) == 2048 && nearest_code(2049.5) == 2050);
    assert(nearest_code(0.5) == 0 && nearest_code(4094.5) == 4094);
    /* The computed ratio can land just below a nominal tie. */
    assert(sample(-0.0025, CLEAN).result == OK);
    assert(sample(0.0025, CLEAN).result == OK);
    assert(sample(-10.24, CLEAN).result == RAIL);
    assert(sample(10.235, CLEAN).result == RAIL);
    assert(sample(NAN, CLEAN).result == INVALID);
    assert(sample(1, (enum injection)99).result == INVALID);
    assert(assess(0, NAN) == INVALID);
    return 0;
}
