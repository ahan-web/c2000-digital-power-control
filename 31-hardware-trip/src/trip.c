#include "trip.h"
#include <stdbool.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

const Route routes[2] = {
    {CBC, 2, 5, 7, 8, 11, 1, 1, 1},
    {OST, 2, 5, 7, 8, 11, 1, 1, 1}
};

static void record(Span *span, int32_t slot)
{
    if (span->first < 0)
        span->first = slot;
    span->last = slot;
}

Trace replay(Route r)
{
    Trace out = {{-1, -1}, {-1, -1}, NULL};
    if (r.wired > 1 || r.active_high > 1 || r.force_low > 1) {
        out.problem = "invalid route bit";
        return out;
    }
    if ((r.mode != CBC && r.mode != OST) ||
        !(0 < r.start && r.start < r.end && r.end < r.boundary && r.boundary < r.review)) {
        out.problem = "invalid pulse or recovery schedule";
        return out;
    }

    bool held = false, flag = false;
    bool low_ok = true, flag_ok = true;
    int32_t release = r.mode == CBC ? r.boundary : r.review;
    for (int32_t t = 0; t <= r.review; ++t) {
        bool pulse = r.start <= t && t < r.end;
        /* An active request takes priority over a release marker. */
        if (r.wired && pulse == (r.active_high == 1))
            held = flag = true;
        else if (r.mode == CBC && t == r.boundary)
            held = false;
        else if (r.mode == OST && t == r.review)
            held = flag = false;

        bool low = held && r.force_low;
        if (low)
            record(&out.low, t);
        if (flag)
            record(&out.flag, t);
        /* Verify every slot, including any holes between the endpoints. */
        low_ok &= low == (t >= r.start && t < release);
        flag_ok &= flag == (t >= r.start && (r.mode == CBC || t < r.review));
    }

    if (out.flag.first < 0)
        out.problem = "no routed event";
    else if (out.flag.first != r.start)
        out.problem = "wrong polarity or onset";
    else if (out.low.first < 0)
        out.problem = "flag without output action";
    else if (out.low.first >= r.isr)
        out.problem = "action did not precede ISR";
    else if (!low_ok)
        out.problem = "incorrect hold interval";
    else if (!flag_ok)
        out.problem = "unexpected flag history";
    return out;
}

#ifndef LAB_NO_MAIN
static void show(Span span)
{
    if (span.first < 0)
        printf("none");
    else
        printf("%" PRId32 "..%" PRId32, span.first, span.last);
}

int main(int argc, char **argv)
{
    bool fault = argc == 2 && strcmp(argv[1], "--fault") == 0;
    if (argc != 1 && !fault)
        return 2;
    int failed = 0;
    for (size_t i = 0; i < 2; ++i) {
        Route r = routes[i];
        if (fault && r.mode == OST)
            r.force_low = 0;
        Trace out = replay(r);
        const char *name = r.mode == CBC ? "CBC" : "OST";
        printf("%s low=", name);
        show(out.low);
        printf(" flag=");
        show(out.flag);
        printf(" ISR=%" PRId16 "\n", r.isr);
        if (out.problem) {
            printf("FAIL %s %s\n", name, out.problem);
            failed = 1;
        }
    }
    if (!failed)
        puts("PASS");
    return failed;
}
#endif
