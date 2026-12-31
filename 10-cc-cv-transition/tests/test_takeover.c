#include "takeover.h"
#include <assert.h>
#include <stdio.h>

static int first_error(Fault fault)
{
    Controller state = {0};
    Selection out;
    for (int k = 0; k < 12; ++k) {
        Sample row = steps[k];
        assert(select_ref(&state, row, fault, &out));
        if (fault == NORMAL) assert(out.event == (k == 2 || k == 8 || k == 11));
        if (state.cv != row.expect_cv || out.ref_ua != (int32_t)row.expected_ma * 1000)
            return k;
    }
    return -1;
}

int main(void)
{
    assert(first_error(NORMAL) == -1);
    assert(first_error(REVERSE) == 0);
    assert(first_error(STALE) == 6);
    assert(first_error(COLD) == 2);
    Selection out;
    for (int sign = -1; sign <= 1; sign += 2) {
        Controller state = {0};
        Sample row = sign > 0 ? steps[0] : steps[6];
        row.sense_mv = row.target_mv - sign * 51;
        assert(select_ref(&state, row, NORMAL, &out) && !state.cv);
        row.sense_mv += sign;
        assert(select_ref(&state, row, NORMAL, &out) && !state.cv);
        ++row.step;
        assert(select_ref(&state, row, NORMAL, &out) && out.event);
        assert(out.ref_ua == (int32_t)row.cc_ma * 1000);
    }
    Controller state = {0};
    Sample row = steps[2];
    row.sense_mv = 4210;
    assert(select_ref(&state, row, NORMAL, &out) && state.x_ua == 6210000);
    row.sense_mv = 4201;
    assert(select_ref(&state, row, NORMAL, &out) && state.x_ua == 6209500);
    state.x_ua = INT32_MIN;
    assert(!select_ref(&state, row, NORMAL, &out) && state.x_ua == INT32_MIN);
    puts("PASS takeover tests");
    return 0;
}
