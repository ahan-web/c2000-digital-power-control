#include "inventory.h"
#include <assert.h>
#include <string.h>

static void check(const Unit *rows, size_t count, int status, const char *expected)
{
    FILE *out = tmpfile();
    char text[256] = {0};
    assert(out && review(rows, count, out) == status);
    rewind(out);
    assert(fread(text, 1, sizeof text, out) < sizeof text && feof(out));
    assert(!strcmp(text, expected));
    fclose(out);
}

int main(void)
{
    Unit r[9];
    const char *pass = "PASS CPU1 CPU2 EABI inventories\n";
    check(clean, 8, 0, pass);
    memcpy(r, clean, sizeof clean);
    r[3].abi = "COFF";
    r[5].needs = "_serve";
    r[7].region = "";
    check(r, 8, 1, "CPU1 math:offset abi=COFF\nCPU2 runtime:init unresolved=_serve\n"
                   "CPU2 buffer unplaced=.bss\n");
    r[5].needs = "serve";
    r[7].region = " \t";
    check(r, 8, 1, "CPU1 math:offset abi=COFF\nCPU2 buffer unplaced=.bss\n");
    memcpy(r, clean, sizeof clean);
    r[0].needs = " _boot   loop\tbias ";
    check(r, 8, 0, pass);
    r[0].needs = "_boot serve loo";
    check(r, 8, 1, "CPU1 vector unresolved=serve\nCPU1 vector unresolved=loo\n");
    r[1].role = "object";
    check(r + 1, 7, 1, "CPU1 entry count=0\nCPU1 rts count=0\n");
    memcpy(r, clean, sizeof clean);
    r[8] = r[7];
    check(r, 9, 1, "CPU2 duplicate queue\n");
    r[8].core = "CM";
    check(r, 9, 1, "unknown core=CM\n");
    return 0;
}
