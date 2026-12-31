#include "ticks.h"
#include <string.h>
#include <inttypes.h>

Audit audit(const Update *rows, size_t length)
{
    Audit a = {0};
    for (int i = 0; i < SLOTS; ++i)
        a.missing[i] = true;
    int last = -1;
    for (size_t i = 0; i < length; ++i) {
        int32_t slot = rows[i].slot;
        if (slot <= last || slot >= SLOTS || rows[i].channel != "XY"[slot % 2]) {
            ++a.invalid;
            continue;
        }
        last = slot;
        a.missing[slot] = false;
        if (rows[i].us != slot * PERIOD_US)
            ++a.offsets;
        /* Strict slot order limits each channel to six timestamps. */
        Cadence *c = &a.channel[slot % 2];
        c->times[c->count++] = rows[i].us;
    }
    for (int i = 0; i < 2; ++i) {
        Cadence *c = &a.channel[i];
        for (int j = 1; j < c->count; ++j) {
            int64_t gap = (int64_t)c->times[j] - c->times[j-1];
            if (j == 1 || gap > c->max_us)
                c->max_us = gap;
            if (gap != 2 * PERIOD_US)
                ++c->bad_gaps;
        }
        if (c->count > 1) {
            int64_t span = (int64_t)c->times[c->count-1] - c->times[0];
            c->mean_us = (double)span / (c->count - 1);
        }
    }
    return a;
}

bool passed(const Audit *a)
{
    for (int i = 0; i < SLOTS; ++i)
        if (a->missing[i])
            return false;
    return !a->invalid && !a->offsets && !a->channel[0].bad_gaps && !a->channel[1].bad_gaps;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    Update rows[SLOTS];
    size_t n = 0;
    for (int slot = 0; slot < SLOTS; ++slot) {
        if (argc == 2 && slot == 4)
            continue;
        rows[n++] = (Update){slot, "XY"[slot % 2], slot * 12};
    }
    Audit a = audit(rows, n);
    for (int i = 0; i < 2; ++i) {
        Cadence c = a.channel[i];
        if (c.count > 1)
            printf("%c n=%d mean=%.1f max=%" PRId64 " us\n",
                   "XY"[i], c.count, c.mean_us, c.max_us);
    }
    if (a.invalid || a.offsets)
        printf("invalid=%zu offsets=%zu\n", a.invalid, a.offsets);
    for (int i = 0; i < SLOTS; ++i)
        if (a.missing[i])
            printf("missing slot=%d channel=%c\n", i, "XY"[i % 2]);
    for (int i = 0; i < 2; ++i) {
        Cadence c = a.channel[i];
        for (int j = 1; j < c.count; ++j) {
            int64_t gap = (int64_t)c.times[j] - c.times[j-1];
            if (gap != 2 * PERIOD_US)
                printf("%c %" PRId32 "->%" PRId32 " gap=%" PRId64 " expected=%d us\n",
                       "XY"[i], c.times[j-1], c.times[j], gap, 2 * PERIOD_US);
        }
    }
    puts(passed(&a) ? "PASS" : "FAIL");
    return !passed(&a);
}
#endif
