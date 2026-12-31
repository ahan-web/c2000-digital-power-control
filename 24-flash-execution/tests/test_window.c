#include "window.h"
#include <assert.h>
#include <string.h>

static void reject(struct operation op, const char *reason)
{
    struct result r = audit(&op);
    assert(r.error && !strcmp(r.error, reason));
}

int main(void)
{
    struct operation op = clear;
    assert(!audit(&op).error);
    op.reads[5].region = BANK_A;
    reject(op, "reads busy bank");
    assert(audit(&op).index == 5);
    op.reads[5].tick = op.issue;
    reject(op, "reads busy bank");
    op.reads[5].tick = op.ready;
    assert(!audit(&op).error);
    op = clear;
    op.reads[5].region = ROM;
    reject(op, "writer path outside modeled RAM");
    op.reads[5].region = BANK_B;
    reject(op, "writer path outside modeled RAM");
    op.reads[5].role = (enum role)99;
    op.reads[5].region = BANK_A;
    reject(op, "unknown read role");
    for (size_t i = 1; i <= 3; ++i) {
        op = clear;
        op.reads[i].tick = op.ready;
        reject(op, "missing writer path evidence");
    }
    op.read_count = 9;
    reject(op, "invalid read count");
    op = clear;
    op.pump[1] = CPU2;
    op.holders = 2;
    reject(op, "pump must belong to writer alone");
    op = clear;
    op.writer = op.pump[0] = CPU2;
    reject(op, "wrong bank for writer");
    op.target = BANK_B;
    op.reads[0].region = op.reads[7].region = BANK_B;
    assert(!audit(&op).error);
    op.accept = 8;
    reject(op, "require issue < ready < verify < accept");
    op.accept = op.verify;
    assert(audit(&op).error);
    op = clear;
    op.status_ok = false;
    reject(op, "command or final status failed");
    op = clear;
    op.issued = false;
    reject(op, "command or final status failed");
    op = clear;
    op.clock_checked = false;
    reject(op, "clock or ECC prerequisite missing");
    op = clear;
    op.ecc_checked = false;
    reject(op, "clock or ECC prerequisite missing");
    op = clear;
    op.readback[1] = 80;
    reject(op, "word mismatch");
    assert(audit(&op).index == 1);
    op.readback[1] = -1;
    reject(op, "invalid 32-bit word");
    op.expected[1] = op.readback[1] = UINT32_MAX;
    assert(!audit(&op).error);
    op.expected[1]++;
    reject(op, "invalid 32-bit word");
    op.count32 = 1;
    reject(op, "incomplete verification range");
    op.expected_count = op.actual_count = 1;
    assert(!audit(&op).error); /* A shortened declaration hides the tail. */
    op.count32 = op.expected_count = op.actual_count = 3;
    reject(op, "incomplete verification range");
    op.count32 = op.expected_count = op.actual_count = 0;
    reject(op, "incomplete verification range");
    return 0;
}
