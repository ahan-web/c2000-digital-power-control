#include "decode.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

struct decoded decode(const int32_t *words, size_t length, enum fault fault)
{
    if (!words || length != 2 || words[0] < 0 || words[0] > UINT16_MAX ||
        words[1] < 0 || words[1] > UINT16_MAX)
        return (struct decoded){LENGTH_OR_WIDTH, 0};
    if ((unsigned)fault > OFFSET)
        return (struct decoded){INVALID_MODE, 0};
    uint32_t hi = (uint32_t)words[fault == SWAP ? 1 : 0];
    uint32_t lo = (uint32_t)words[fault == SWAP ? 0 : 1];
    if ((hi >> 12) != 0xA)
        return (struct decoded){STATUS, 0};
    if (hi & 0x0FFC)
        return (struct decoded){PADDING, 0};

    uint32_t raw = ((hi & 3u) << 16) | lo;
    if (fault == TRUNCATE)
        raw &= ~UINT32_C(3);
    if (fault == SHIFT)
        raw >>= 1;

    /* All 18 bits fit before the signed subtraction. */
    int32_t value = (int32_t)raw;
    if (fault == OFFSET)
        value -= 131072;
    else if (raw & UINT32_C(0x20000))
        value -= 262144;
    return (struct decoded){OK, value};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    enum fault fault = CLEAN;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        fault = TRUNCATE;
    else if (argc == 2 && !strcmp(argv[1], "shift"))
        fault = SHIFT;
    else if (argc == 2 && !strcmp(argv[1], "swap"))
        fault = SWAP;
    else if (argc == 2 && !strcmp(argv[1], "offset"))
        fault = OFFSET;
    else if (argc != 1)
        return 2;

    const struct { const char *name; int32_t words[2], expected; } vectors[] = {
        {"zero", {0xA000, 0}, 0}, {"one", {0xA000, 1}, 1},
        {"two", {0xA000, 2}, 2}, {"three", {0xA000, 3}, 3},
        {"max", {0xA001, 0xFFFF}, 131071}, {"min", {0xA002, 0}, -131072},
        {"minus_one", {0xA003, 0xFFFF}, -1}, {"split", {0xA001, 3}, 65539}
    };
    const char *message[] = {"ok", "length-or-width", "status", "padding", "invalid mode"};
    int errors = 0;
    for (size_t i = 0; i < sizeof vectors / sizeof vectors[0]; ++i) {
        struct decoded d = decode(vectors[i].words, 2, fault);
        printf("%s expected=%" PRId32 " got=", vectors[i].name, vectors[i].expected);
        if (d.error)
            puts(message[d.error]);
        else
            printf("%" PRId32 "\n", d.count);
        errors += d.error != OK || d.count != vectors[i].expected;
    }
    printf("mismatches=%d\n", errors);
    return errors != 0;
}
#endif
