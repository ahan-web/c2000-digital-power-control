#include "receive.h"
#include <assert.h>
#include <string.h>

static void check(Target target, const uint8_t *ref, size_t length,
                  const Fragment *rows, size_t n, int status, const char *expected_text)
{
    FILE *out = tmpfile();
    char text[128];
    assert(out && receive(target, ref, length, rows, n, out) == status);
    rewind(out);
    assert(fgets(text, sizeof text, out) && !strcmp(text, expected_text));
    assert(fgetc(out) == EOF && feof(out));
    fclose(out);
}

int main(void)
{
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (i == j)
                continue;
            Fragment order[] = {arrivals[i], arrivals[j], arrivals[3-i-j]};
            check(CPU2, expected, 8, order, 3, 0, "CANDIDATE target=CPU2 unique=8 received=10 writes=0\n");
        }
    }
    check(CPU2, expected, 8, gap, 3, 1, "REJECT gap at=2 unique=6 received=8\n");
    Fragment rows[] = {
        {CPU2, 0, 8, {0x10, 0x21, 0x32, 0x43, 0x54, 0x65, 0x76, 0x87}},
        {CPU2, 2, 2, {0x32, 0xff}}
    };
    check(CPU2, expected, 8, rows, 2, 1, "REJECT conflict at=3\n");
    rows[0].target = CPU1;
    check(CPU2, expected, 8, rows, 1, 1, "REJECT target=CPU1 expected=CPU2\n");
    check(CPU1, expected, 8, rows, 1, 0,
          "CANDIDATE target=CPU1 unique=8 received=8 writes=0\n");
    rows[0].target = CPU2;
    rows[0].data[7] = 0x88;
    check(CPU2, expected, 8, rows, 1, 1, "REJECT content at=7\n");
    rows[0].data[0] = 0;
    check(CPU2, expected, 8, rows, 2, 1, "REJECT conflict at=3\n");
    rows[0].length = 1;
    check(CPU2, expected, 8, rows, 1, 1, "REJECT content at=0\n");
    rows[0].offset = -1;
    check(CPU2, expected, 8, rows, 1, 1, "REJECT range at=-1\n");
    rows[0].offset = 8;
    check(CPU2, expected, 8, rows, 1, 1, "REJECT range at=8\n");
    rows[0].offset = 7;
    rows[0].length = SIZE_MAX;
    check(CPU2, expected, 8, rows, 1, 1, "REJECT range at=7\n");
    rows[0].length = 0;
    check(CPU2, expected, 8, rows, 1, 1, "REJECT range at=7\n");
    check(CPU2, NULL, 0, NULL, 0, 1, "REJECT empty reference\n");
    check(CPU2, expected, 8, NULL, 0, 1, "REJECT gap at=0 unique=0 received=0\n");
    uint8_t zeros[CAPACITY + 1] = {0};
    Fragment full = {CPU2, 0, CAPACITY, {0}};
    check(CPU2, zeros, CAPACITY, &full, 1, 0, "CANDIDATE target=CPU2 unique=32 received=32 writes=0\n");
    check(CPU2, zeros, CAPACITY+1, &full, 1, 1, "REJECT invalid reference\n");
    return 0;
}
