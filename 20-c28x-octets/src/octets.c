#include "octets.h"
#include <float.h>
#include <limits.h>
#include <math.h>
#include <string.h>

_Static_assert(CHAR_BIT == 8 && FLT_RADIX == 2 &&
               sizeof(float) == 4 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128 &&
               sizeof(double) == 8 && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024,
               "Use a host with octet bytes and IEEE binary32/binary64");

const Vector vectors[3] = {
    { 1.5,  0xa17c, {0x3f, 0xc0, 0, 0, 0xa1, 0x7c}, 6, COFF, 4},
    {-2.25, 0x35e1, {0xc0, 0x10, 0, 0, 0x35, 0xe1}, 6, EABI, 8},
    { 0,    0x7d04, {0x00, 0x00, 0, 0, 0x7d, 0x04}, 6, EABI, 8}
};

static void put_be(uint8_t *dest, uint64_t value, size_t width)
{
    while (width) {
        dest[--width] = (uint8_t)value;
        value >>= 8;
    }
}

static uint16_t word(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] << 8 | p[1]);
}

size_t pack_probe(uint8_t record[static 10], float current, uint16_t tag, Abi abi)
{
    size_t offset = abi == COFF ? 4 : 8;
    if (abi == COFF) {
        uint32_t bits;
        memcpy(&bits, &current, sizeof bits);
        put_be(record, bits, offset);
    } else {
        double value = current;
        uint64_t bits;
        memcpy(&bits, &value, sizeof bits);
        put_be(record, bits, offset);
    }
    put_be(record + offset, tag, 2);
    return offset;
}

int check_vector(const Vector *v, FILE *out)
{
    if (!isfinite(v->amps) || fabs(v->amps) > FLT_MAX ||
        (v->abi != COFF && v->abi != EABI)) {
        fputs("invalid vector\n", out);
        return 1;
    }
    float current = (float)v->amps;
    if ((double)current != v->amps) {
        fputs("round trip mismatch\n", out);
        return 1;
    }
    uint32_t bits;
    memcpy(&bits, &current, sizeof bits);
    uint8_t direct[6], wire[6];
    put_be(direct, bits, 4);
    put_be(direct + 4, v->tag, 2);

    uint16_t words[] = {(uint16_t)(bits >> 16), (uint16_t)bits, v->tag};
    size_t count = sizeof words / sizeof *words;
    for (size_t i = 0; i < count; ++i) {
        wire[2*i] = (uint8_t)(words[i] >> 8);
        wire[2*i+1] = (uint8_t)words[i];
    }
    if (memcmp(wire, v->golden, sizeof wire) || memcmp(direct, v->golden, sizeof direct)) {
        fputs("reference mismatch\n", out);
        return 1;
    }
    /* Decode each path with the other path's grouping. */
    uint32_t joined = (uint32_t)word(direct) << 16 | word(direct + 2);
    uint32_t scalar = 0;
    for (size_t i = 0; i < 4; ++i)
        scalar = (scalar << 8) | wire[i];
    float decoded;
    memcpy(&decoded, &joined, sizeof decoded);
    if (decoded != v->amps || scalar != bits || word(direct + 4) != v->tag ||
        word(wire + 4) != v->tag) {
        fputs("round trip mismatch\n", out);
        return 1;
    }
    if (v->sent_octets != sizeof wire) {
        fprintf(out, "sent=%zu expected=%zu octets\n", v->sent_octets, sizeof wire);
        return 1;
    }

    /* Separate packed probe. Its width follows the modeled ABI. */
    uint8_t record[10];
    size_t offset = pack_probe(record, current, v->tag, v->abi);
    if (v->tag_offset != offset) {
        fprintf(out, "double_tag_offset=%zu expected=%zu octets\n", v->tag_offset, offset);
        return 1;
    }
    if (memcmp(record + v->tag_offset, v->golden + 4, 2)) {
        fputs("tag mismatch\n", out);
        return 1;
    }
    fputs("PASS ", out);
    for (size_t i = 0; i < sizeof wire; ++i)
        fprintf(out, "%02x", (unsigned)wire[i]);
    fprintf(out, " words=%zu octets=%zu double_tag_offset=%zu\n", count, sizeof wire, offset);
    return 0;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Vector rows[3];
    memcpy(rows, vectors, sizeof rows);
    size_t count = 3;
    if (argc == 2 && !strcmp(argv[1], "--fault")) {
        rows[0].sent_octets = 3;
        rows[1].tag_offset = 4;
        count = 2;
    } else if (argc != 1) {
        return 2;
    }
    int failed = 0;
    for (size_t i = 0; i < count; ++i)
        failed |= check_vector(&rows[i], stdout);
    return failed;
}
#endif
