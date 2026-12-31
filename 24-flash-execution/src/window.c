#include "window.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

const struct operation clear = {
    .writer = CPU1, .target = BANK_A, .pump = {CPU1}, .holders = 1,
    .clock_checked = true, .ecc_checked = true, .issued = true, .status_ok = true,
    .issue = 3, .ready = 9, .verify = 10, .accept = 11,
    .reads = {{2, MANAGER, BANK_A}, {3, API, RAM}, {4, CALLER, RAM},
              {5, WAIT, RAM}, {6, ISR, RAM}, {7, TABLE, RAM},
              {8, HELPER, RAM}, {9, MANAGER, BANK_A}},
    .read_count = 8, .expected = {37, 81}, .readback = {37, 81},
    .expected_count = 2, .actual_count = 2, .count32 = 2
};

struct result audit(const struct operation *op)
{
    if (!((op->writer == CPU1 && op->target == BANK_A) ||
          (op->writer == CPU2 && op->target == BANK_B)))
        return (struct result){"wrong bank for writer", 0};
    if (op->holders != 1 || op->pump[0] != op->writer)
        return (struct result){"pump must belong to writer alone", 0};
    if (!op->clock_checked || !op->ecc_checked)
        return (struct result){"clock or ECC prerequisite missing", 0};
    if (!(op->issue < op->ready && op->ready < op->verify && op->verify < op->accept))
        return (struct result){"require issue < ready < verify < accept", 0};
    if (!op->issued || !op->status_ok)
        return (struct result){"command or final status failed", 0};

    if (op->read_count > sizeof op->reads / sizeof op->reads[0])
        return (struct result){"invalid read count", 0};
    bool api = false, caller = false, wait = false;
    for (size_t i = 0; i < op->read_count; ++i) {
        struct access a = op->reads[i];
        if (a.tick < op->issue || a.tick >= op->ready)
            continue;
        if ((unsigned)a.role > HELPER)
            return (struct result){"unknown read role", i};
        if (a.region == op->target)
            return (struct result){"reads busy bank", i};
        if (a.region != RAM)
            return (struct result){"writer path outside modeled RAM", i};
        api |= a.role == API;
        caller |= a.role == CALLER;
        wait |= a.role == WAIT;
    }
    if (!api || !caller || !wait)
        return (struct result){"missing writer path evidence", 0};

    if (!op->count32 || op->count32 > sizeof op->expected / sizeof op->expected[0] ||
        op->expected_count != op->count32 || op->actual_count != op->count32)
        return (struct result){"incomplete verification range", 0};
    for (size_t i = 0; i < op->count32; ++i) {
        int64_t want = op->expected[i], got = op->readback[i];
        if (want < 0 || want > UINT32_MAX || got < 0 || got > UINT32_MAX)
            return (struct result){"invalid 32-bit word", i};
        if (want != got)
            return (struct result){"word mismatch", i};
    }
    return (struct result){NULL, 0};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    struct operation op = clear;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        op.reads[5].region = BANK_A;
    else if (argc == 2 && !strcmp(argv[1], "owners")) {
        op.pump[1] = CPU2;
        op.holders = 2;
    } else if (argc == 2 && !strcmp(argv[1], "early"))
        op.accept = 8;
    else if (argc == 2 && !strcmp(argv[1], "mismatch"))
        op.readback[1] = 80;
    else if (argc != 1)
        return 2;

    struct result r = audit(&op);
    char bank = op.target == BANK_A ? 'A' : 'B';
    if (!r.error) {
        printf("PASS CPU%d bank=%c busy=[%" PRIu32 ",%" PRIu32 ") verified=%zu words32\n",
               (int)op.writer, bank, op.issue, op.ready, op.count32);
        return 0;
    }
    if (!strcmp(r.error, "reads busy bank")) {
        const char *roles[] = {"manager", "api", "caller", "wait", "isr", "table", "helper"};
        struct access a = op.reads[r.index];
        printf("FAIL tick=%" PRIu32 " %s %s %c\n", a.tick, roles[a.role], r.error, bank);
    } else if (!strcmp(r.error, "word mismatch")) {
        printf("FAIL word[%zu] expected=%" PRId64 " read=%" PRId64 "\n",
               r.index, op.expected[r.index], op.readback[r.index]);
    } else {
        printf("FAIL %s\n", r.error);
    }
    return 1;
}
#endif
