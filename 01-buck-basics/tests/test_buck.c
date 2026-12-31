#include "buck.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Result r = check((Point){12000, 400, 6000});
    assert(r.output_uv == 4800000 && r.error_uv == -1200000 && r.verdict == OUTSIDE);
    assert(check((Point){12000, 500, 6000}).verdict == PASS);
    assert(check((Point){12000, 400, 4800}).verdict == PASS);
    for (int sign = -1; sign <= 1; sign += 2) {
        assert(check((Point){15000, 400, 6000 + sign}).verdict == PASS);
        assert(check((Point){15000, 400, 6000 + 2 * sign}).verdict == OUTSIDE);
    }
    assert(check((Point){10001, 1, 9}).error_uv == 1001);
    assert(check((Point){10001, 1, 9}).verdict == OUTSIDE);
    r = check((Point){10999, 1, 12});
    assert(r.error_uv == -1001 && r.verdict == OUTSIDE);
    assert(check((Point){0, 250, 0}).verdict == INVALID);
    assert(check((Point){8000, 0, 0}).verdict == INVALID);
    assert(check((Point){8000, 1000, 8000}).verdict == INVALID);
    assert(check((Point){INT32_MAX, 999, INT32_MIN}).error_uv > INT32_MAX);
    puts("PASS");
}
