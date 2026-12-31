#include "paths.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

static void check(Switch s, int paths, unsigned mismatch)
{
    Result r = evaluate(s);
    assert(r.paths == paths && r.mismatch == mismatch);
}

int main(void)
{
    const int expected[] = {LR, LR | RL, 0, LR | RL, 0};
    for (size_t i = 0; i < 5; ++i)
        check(normal[i], expected[i], 0);

    check((Switch){SOURCE, UNKNOWN, UNKNOWN, NEITHER}, -1, 0);
    check((Switch){SOURCE, OFF, UNKNOWN, NEITHER}, -1, 0);
    check((Switch){SINGLE, OFF, OFF, NEITHER}, -1, 0);
    check((Switch){SINGLE, OFF, ABSENT, NEITHER}, LR, LR);
    check((Switch){SOURCE, SHORT, OFF, NEITHER}, LR, LR);
    check((Switch){SOURCE, OFF, SHORT, NEITHER}, RL, RL);
    check((Switch){DRAIN, SHORT, OFF, NEITHER}, RL, RL);
    check((Switch){DRAIN, OFF, SHORT, NEITHER}, LR, LR);
    check((Switch){SOURCE, ON, OFF, NEITHER}, LR, LR);
    check((Switch){SOURCE, SHORT, SHORT, NEITHER}, LR | RL, LR | RL);
    check((Switch){SOURCE, SHORT, SHORT, BOTH}, LR | RL, 0);
    check((Switch){DRAIN, OFF, OFF, BOTH}, 0, LR | RL);
    puts("PASS");
}
