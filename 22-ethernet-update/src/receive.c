#include "receive.h"
#include <inttypes.h>
#include <stdbool.h>
#include <string.h>

const uint8_t expected[8] = {0x10, 0x21, 0x32, 0x43, 0x54, 0x65, 0x76, 0x87};

const Fragment arrivals[3] = {
    {CPU2, 4, 4, {0x54, 0x65, 0x76, 0x87}},
    {CPU2, 0, 4, {0x10, 0x21, 0x32, 0x43}},
    {CPU2, 2, 2, {0x32, 0x43}}
};

const Fragment gap[3] = {
    {CPU2, 4, 4, {0x54, 0x65, 0x76, 0x87}},
    {CPU2, 0, 2, {0x10, 0x21}},
    {CPU2, 0, 2, {0x10, 0x21}}
};

int receive(Target target, const uint8_t *reference, size_t length,
            const Fragment *rows, size_t count, FILE *out)
{
    static const char *const names[] = {"CPU1", "CPU2"};
    uint8_t staged[CAPACITY];
    bool seen[CAPACITY] = {false};
    size_t unique = 0, received = 0;
    if (!length) {
        fputs("REJECT empty reference\n", out);
        return 1;
    }
    if (length > CAPACITY || (unsigned)target > CPU2) {
        fputs("REJECT invalid reference\n", out);
        return 1;
    }
    for (size_t i = 0; i < count; ++i) {
        const Fragment *f = &rows[i];
        if (f->target != target) {
            fprintf(out, "REJECT target=%s expected=%s\n",
                    (unsigned)f->target <= CPU2 ? names[f->target] : "?", names[target]);
            return 1;
        }
        /* Check the signed start before subtraction. Never add an untrusted length. */
        if (!f->length || f->offset < 0 || f->offset >= CAPACITY ||
            (size_t)f->offset >= length || f->length > length - (size_t)f->offset) {
            fprintf(out, "REJECT range at=%" PRId32 "\n", f->offset);
            return 1;
        }
        if (f->length > SIZE_MAX - received) {
            fputs("REJECT received count overflow\n", out);
            return 1;
        }
        received += f->length;
        for (size_t j = 0; j < f->length; ++j) {
            size_t pos = (size_t)f->offset + j;
            if (!seen[pos]) {
                staged[pos] = f->data[j];
                seen[pos] = true;
                ++unique;
            } else if (staged[pos] != f->data[j]) {
                fprintf(out, "REJECT conflict at=%zu\n", pos);
                return 1;
            }
        }
    }
    /* Wait for batch closure even after full coverage. */
    for (size_t pos = 0; pos < length; ++pos) {
        if (!seen[pos]) {
            fprintf(out, "REJECT gap at=%zu unique=%zu received=%zu\n", pos, unique, received);
            return 1;
        }
        if (staged[pos] != reference[pos]) {
            fprintf(out, "REJECT content at=%zu\n", pos);
            return 1;
        }
    }
    fprintf(out, "CANDIDATE target=%s unique=%zu received=%zu writes=0\n",
            names[target], unique, received);
    return 0;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    const Fragment *rows = arrivals;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        rows = gap;
    else if (argc != 1)
        return 2;
    return receive(CPU2, expected, sizeof expected, rows, 3, stdout);
}
#endif
