#include "calibrate.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double mean(Anchor a)
{
    return ((double)a.counts[0] + a.counts[1]) / 2;
}

const char *fit(const Table *t, Record *out)
{
    if (!t->unit || strcmp(t->unit, "A"))
        return "expected A";
    Record r = {.left = mean(t->low), .right = mean(t->high), .count = t->count};
    double span = r.right - r.left;
    if (span < 100 || t->high.ma <= t->low.ma)
        return "invalid anchor span";
    r.slope = ((double)t->high.ma - t->low.ma) / (1000 * span);
    r.zero = r.left - (t->low.ma / 1000.0) / r.slope;

    if (r.count > MAX_KNOTS)
        return "too many knots";
    if (r.count && (t->residual[0].code != r.left || t->residual[0].amps != 0 ||
                    t->residual[r.count-1].code != r.right ||
                    t->residual[r.count-1].amps != 0))
        return "residual endpoints must preserve anchors";
    double previous = 0;
    for (size_t i = 0; i < r.count; ++i) {
        Point p = t->residual[i];
        if (!isfinite(p.code) || !isfinite(p.amps) || p.code < 0 || p.code > UINT16_MAX ||
            fabs(p.amps) > INT32_MAX / 1000.0)
            return "invalid knot";
        double corrected = (p.code - r.zero) * r.slope + p.amps;
        if (i) {
            Point prev = r.residual[i-1];
            if (p.code <= prev.code)
                return "unordered knots";
            if (r.slope * (p.code - prev.code) + p.amps - prev.amps <= 0 ||
                corrected <= previous)
                return "nonmonotone output";
        }
        previous = corrected;
        r.residual[i] = p;
    }
    *out = r;
    return NULL;
}

bool convert(const Record *r, double code, double *amps)
{
    if (r->count > MAX_KNOTS || !(r->left <= code && code <= r->right))
        return false;
    double value = (code - r->zero) * r->slope;
    for (size_t i = 1; i < r->count; ++i) {
        Point a = r->residual[i-1], b = r->residual[i];
        if (code <= b.code) {
            value += code == b.code ? b.amps :
                     (b.amps - a.amps) * (code - a.code) / (b.code - a.code) + a.amps;
            break;
        }
    }
    *amps = value;
    return true;
}

/* Round-trip each floating field through host text, without saving struct bytes. */
static bool restore(double value, double *out)
{
    char text[64], *end;
    int n = snprintf(text, sizeof text, "%a", value);
    if (n <= 0 || (size_t)n >= sizeof text)
        return false;
    *out = strtod(text, &end);
    return !*end && *out == value;
}

bool round_trip(const Record *r, Record *out)
{
    if (r->count > MAX_KNOTS)
        return false;
    Record copy = {.count = r->count};
    if (!restore(r->left, &copy.left) || !restore(r->right, &copy.right) ||
        !restore(r->slope, &copy.slope) || !restore(r->zero, &copy.zero))
        return false;
    for (size_t i = 0; i < r->count; ++i)
        if (!restore(r->residual[i].code, &copy.residual[i].code) ||
            !restore(r->residual[i].amps, &copy.residual[i].amps))
            return false;
    *out = copy;
    return true;
}

bool within(double error_a)
{
    return fabs(error_a) <= 0.03 + 1e-12;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Table t = {"A", {{1199,1201},-3000}, {{2398,2402},3000},
               3, {{1200,0}, {1800,0.08}, {2400,0}}};
    const Point checks[] = {{1500,-1.45}, {2100,1.53}};
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        t.count = 0;
    else if (argc == 2 && !strcmp(argv[1], "--unit"))
        t.unit = "mA";
    else if (argc == 2 && !strcmp(argv[1], "--coincident"))
        t.high = (Anchor){{1198,1202},3000};
    else if (argc == 2 && !strcmp(argv[1], "--reversed")) {
        t.count = 4;
        t.residual[3] = t.residual[2];
        t.residual[2] = (Point){1700,0.04};
    } else if (argc != 1)
        return 2;
    Record r, copy;
    const char *error = fit(&t, &r);
    if (error || !round_trip(&r, &copy)) {
        printf("FAIL %s\n", error ? error : "round trip");
        return 1;
    }
    printf("slope=%.6f A/count zero=%.2f counts\n", r.slope, r.zero);
    int failed = 0;
    for (size_t i = 0; i < sizeof checks / sizeof *checks; ++i) {
        double before, after, code = checks[i].code;
        if (!convert(&r, code, &before) || !convert(&copy, code, &after)) {
            puts("FAIL outside calibrated range");
            return 1;
        }
        double diff = after - checks[i].amps;
        printf("%g ref=%.3f before=%.3f after=%.3f error=%+.3f A\n",
               code, checks[i].amps, before, after, diff);
        if (before != after || !within(diff)) {
            printf("FAIL %g %s\n", code, before != after ? "round trip" :
                   "exceeds 0.03 A tolerance");
            failed = 1;
        }
    }
    if (!failed)
        puts("PASS");
    return failed;
}
#endif
