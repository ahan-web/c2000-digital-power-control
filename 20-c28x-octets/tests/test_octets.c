#include "octets.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static void check(Vector row, int status, const char *expected)
{
    FILE *out = tmpfile();
    char text[128];
    assert(out && check_vector(&row, out) == status);
    rewind(out);
    assert(fgets(text, sizeof text, out) && !strcmp(text, expected));
    assert(fgetc(out) == EOF && feof(out));
    fclose(out);
}

int main(void)
{
    uint8_t record[10];
    const uint8_t wide[] = {0xc0, 2, 0, 0, 0, 0, 0, 0, 0x35, 0xe1};
    assert(pack_probe(record, 1.5f, 0xa17c, COFF) == 4);
    assert(!memcmp(record, vectors[0].golden, 6));
    assert(pack_probe(record, -2.25f, 0x35e1, EABI) == 8);
    assert(!memcmp(record, wide, 10));
    check(vectors[0], 0, "PASS 3fc00000a17c words=3 octets=6 double_tag_offset=4\n");
    check(vectors[1], 0, "PASS c010000035e1 words=3 octets=6 double_tag_offset=8\n");
    check(vectors[2], 0, "PASS 000000007d04 words=3 octets=6 double_tag_offset=8\n");
    Vector row = vectors[0];
    row.sent_octets = 3;
    check(row, 1, "sent=3 expected=6 octets\n");
    row.golden[0] = 0xc0;
    row.golden[1] = 0x3f;
    check(row, 1, "reference mismatch\n");
    row = vectors[1];
    row.tag_offset = 4;
    check(row, 1, "double_tag_offset=4 expected=8 octets\n");
    row = (Vector){0, 0, {0}, 6, EABI, 4};
    check(row, 1, "double_tag_offset=4 expected=8 octets\n");
    row = (Vector){1.0001220703125, 1, {0x3f, 0x80, 4, 0, 0, 1}, 6, EABI, 8};
    check(row, 0, "PASS 3f8004000001 words=3 octets=6 double_tag_offset=8\n");
    row.amps += 0x1p-30;
    check(row, 1, "round trip mismatch\n");
    row.amps = NAN;
    check(row, 1, "invalid vector\n");
    return 0;
}
