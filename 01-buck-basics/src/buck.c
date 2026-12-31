#include "buck.h"
#include <stdio.h>
#include <string.h>

Result check(Point p)
{
    if (p.input_mv <= 0 || p.duty_per_mille <= 0 || p.duty_per_mille >= 1000)
        return (Result){.verdict = INVALID};

    /* mV times thousandths gives microvolts, with no division at the boundary. */
    int64_t output = (int64_t)p.input_mv * p.duty_per_mille;
    int64_t error = output - (int64_t)p.target_mv * 1000;
    return (Result){output, error, error >= -1000 && error <= 1000 ? PASS : OUTSIDE};
}

#ifndef LAB_NO_MAIN
static int show(const char *name, Point point)
{
    Result r = check(point);
    if (r.verdict == INVALID) {
        printf("%s FAIL invalid input or duty\n", name);
        return 1;
    }
    int places = r.error_uv % 100 ? 6 : 4;
    printf("%s output=%.*f V error=%+.*f V %s\n", name,
           places, r.output_uv / 1e6, places, r.error_uv / 1e6,
           r.verdict == PASS ? "PASS" : "FAIL outside voltage tolerance");
    return r.verdict != PASS;
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    int failed = show("base", (Point){15000, 400, 6000});
    if (argc == 2)
        return failed | show("held", (Point){12000, 400, 6000});

    failed |= show("adjusted", (Point){12000, 500, 6000});
    failed |= show("fixed", (Point){12000, 400, 4800});
    return failed;
}
#endif
