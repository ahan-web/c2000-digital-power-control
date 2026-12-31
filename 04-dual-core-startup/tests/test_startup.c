#include "startup.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_error(const char *issue, const char *expected)
{
    assert(issue && !strcmp(issue, expected));
}

int main(void)
{
    Event events[] = {
        {LINK,CPU1,LOOP,7}, {LINK,CPU2,HOST,7},
        {COPY,CPU1,LOOP,7}, {COPY,CPU2,HOST,7},
        {OWNER,CPU1,PWM,7}, {BOOT,CPU1,PEER,7},
        {REGISTER,CPU1,LOOP,7}, {READY,CPU2,HOST,7},
        {ENABLE,CPU1,LOOP,7}, {CONSUME,CPU1,LOOP,7}
    };
    assert(!check(events, 10, 7));
    expect_error(check(events, 9, 7), "no consumption");
    expect_error(check(events, 10, 8), "stale link");
    expect_error(check(events+1, 9, 7), "missing run section for loop");
    events[7].epoch = 6;
    expect_error(check(events, 10, 7), "stale ready");
    events[7].epoch = 7;
    Event enable = events[8], ready = events[7];
    events[8] = events[9];
    expect_error(check(events, 9, 7), "registered only");
    events[7] = enable;
    expect_error(check(events, 10, 7), "peer not ready");
    events[8] = ready;
    assert(!check(events, 10, 7));
    events[4].core = CPU2;
    expect_error(check(events, 10, 7), "loop prerequisites missing");
    events[5] = (Event){OWNER,CPU1,PWM,7};
    expect_error(check(events, 10, 7), "conflicting PWM owners");
    events[4].core = CPU1;
    expect_error(check(events, 10, 7), "peer not initialized");
    puts("PASS");
}
