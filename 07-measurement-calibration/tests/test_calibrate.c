#include "calibrate.h"
#include <assert.h>
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <string.h>

static void expect_error(const char *issue, const char *expected)
{
    assert(issue && !strcmp(issue, expected));
}

int main(void)
{
    Table t = {"A", {{1199,1201},-3000}, {{2398,2402},3000},
               3, {{1200,0}, {1800,0.08}, {2400,0}}};
    Record r, copy;
    assert(!fit(&t, &r) && round_trip(&r, &copy));
    assert(r.zero == 1800 && r.slope == 0.005);
    const Point checks[] = {{1200,-3}, {1500,-1.46}, {1800,0.08}, {2100,1.54}, {2400,3}};
    for (size_t i = 0; i < sizeof checks / sizeof *checks; ++i) {
        double a, b;
        assert(convert(&r, checks[i].code, &a) && convert(&copy, checks[i].code, &b));
        assert(a == b && fabs(a - checks[i].amps) < 1e-12);
    }
    double a;
    assert(convert(&r, 1784, &a) && a < 0);
    assert(convert(&r, 1785, &a) && a > 0);
    assert(!convert(&r, 2401, &a) && !convert(&r, NAN, &a));
    Table flat = {"A", {{1200,1200},1000000000}, {{2400,2400},1000001000},
                  3, {{1200,0}, {1800,-0.5 + DBL_EPSILON}, {2400,0}}};
    expect_error(fit(&flat, &r), "nonmonotone output");
    t.residual[1].amps = 4;
    expect_error(fit(&t, &r), "nonmonotone output");
    t.residual[1].code = 1200;
    expect_error(fit(&t, &r), "unordered knots");
    t.residual[0].amps = 1;
    assert(fit(&t, &r));
    t.count = 0;
    assert(!fit(&t, &r));
    assert(convert(&r, 1500, &a) && !within(a + 1.45));
    assert(convert(&r, 2100, &a) && within(a - 1.53) && !within(a - 1.530001));
    t.high = (Anchor){{1300,1300},3000};
    assert(!fit(&t, &r));
    t.high.counts[0] = 1299;
    expect_error(fit(&t, &r), "invalid anchor span");
    t.unit = "mA";
    expect_error(fit(&t, &r), "expected A");
    puts("PASS");
}
