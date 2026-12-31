#include "difference.h"
#include <assert.h>
#include <math.h>
#include <float.h>
#include <stdio.h>

int main(void)
{
    Group g = {0};
    Circuit c = {16000,625,375,5000,2000,50,200,DISCHARGE};
    Evaluation r = evaluate(c, &g);
    assert(!r.issues && r.delta_uv == 4000000);
    assert(r.steady_a == -0.5 && r.slope_a_s == -28);
    c.prediction = CHARGE;
    assert(evaluate(c, &g).issues == WRONG_DIRECTION);
    c.prediction = DISCHARGE;
    c.a_per_mille = 750;
    c.b_per_mille = 500;
    assert(!evaluate(c, &g).issues);
    ++c.a_per_mille;
    r = evaluate(c, &g);
    assert(r.issues == DRIFT && r.delta_uv == 4016000);
    assert(fabs(r.slope_a_s + 27.68) < 64 * DBL_EPSILON);
    --c.a_per_mille;
    c.prediction = ZERO;
    for (int sign = -1; sign <= 1; sign += 2) {
        c.emf_mv = 4000 + 2 * sign;
        assert(!evaluate(c, &g).issues);
        c.emf_mv += sign;
        assert(evaluate(c, &g).actual == (sign > 0 ? DISCHARGE : CHARGE));
    }
    c.a_per_mille = 0;
    c.b_per_mille = 1000;
    assert(evaluate(c, &g).issues == (DRIFT | WRONG_DIRECTION));
    c.a_per_mille = 1001;
    assert(evaluate(c, &g).issues == INVALID);
    c.a_per_mille = 1000;
    c.inductance_mh = 0;
    assert(evaluate(c, &g).issues == INVALID);
    puts("PASS");
}
