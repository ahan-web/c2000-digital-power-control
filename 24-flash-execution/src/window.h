#ifndef WINDOW_H
#define WINDOW_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

enum cpu { CPU1 = 1, CPU2 = 2 };
enum region { BANK_A, BANK_B, RAM, ROM };
enum role { MANAGER, API, CALLER, WAIT, ISR, TABLE, HELPER };
struct access {
    uint32_t tick;
    enum role role;
    enum region region;
};
struct operation {
    enum cpu writer;
    enum region target;
    enum cpu pump[2];
    size_t holders;
    bool clock_checked, ecc_checked, issued, status_ok;
    uint32_t issue, ready, verify, accept;
    struct access reads[8];
    size_t read_count;
    /* Keep raw integers wide enough to reject out-of-range words. */
    int64_t expected[2], readback[2];
    size_t expected_count, actual_count, count32;
};
struct result {
    const char *error;
    size_t index; /* Read or word index for a conflict or mismatch. */
};
extern const struct operation clear;
struct result audit(const struct operation *op);

#endif
