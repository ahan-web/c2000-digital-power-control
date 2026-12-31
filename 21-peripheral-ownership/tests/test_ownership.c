#include "ownership.h"
#include <assert.h>
#include <string.h>

static void check(const Event *rows, size_t count, int status, const char *expected)
{
    FILE *out = tmpfile();
    char text[512] = {0};
    assert(out && review(rows, count, out) == status);
    rewind(out);
    assert(fread(text, 1, sizeof text, out) < sizeof text && feof(out));
    assert(!strcmp(text, expected));
    fclose(out);
}

int main(void)
{
    check(ready, 16, 0, "PASS sample=CPU2 net=CM\n");
    check(race, 19, 1, "7 sample CPU1 duplicate init\n13 net CM before init\n"
                       "17 net CM empty vector\n");
    check(ready, 8, 1, "net incomplete service\n");
    Event r[16];
    memcpy(r, ready, sizeof r);
    /* IRQ can succeed even when no polling access was recorded. */
    r[13] = ready[14];
    r[14] = ready[15];
    check(r, 15, 1, "net incomplete service\n");
    r[13] = ready[13];
    r[14] = ready[15];
    r[15] = ready[14];
    check(r, 16, 1, "15 net CM empty vector\nnet incomplete service\n");
    r[14] = ready[14];
    r[15] = ready[15];
    r[15].actor = CPU2;
    check(r, 16, 1, "16 net CPU2 expected CM for irq\nnet incomplete service\n");
    memcpy(r, ready, sizeof r);
    r[0].actor = CPU2;
    check(r, 8, 1, "1 sample CPU2 expected CPU1 for pins\n6 sample CPU2 missing pins\n"
                   "7 sample CPU2 before init\n8 sample CPU2 before init\n"
                   "sample incomplete service\nnet incomplete service\n");
    const Event short_trace[] = {
        {SAMPLE, CPU2, BUFFER}, {SAMPLE, CPU2, BOOT}, {SAMPLE, CPU2, INIT}
    };
    check(short_trace, 3, 1, "1 sample CPU2 service core offline\n"
                             "3 sample CPU2 missing buffer,clock,pins\n"
                             "sample incomplete service\nnet incomplete service\n");
    return 0;
}
