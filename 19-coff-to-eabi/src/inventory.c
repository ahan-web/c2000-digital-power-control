#include "inventory.h"
#include <string.h>

const Unit clean[8] = {
    {"CPU1", "entry",  "vector",       "EABI", "start", "_boot", ".text",  "ROM"},
    {"CPU1", "rts",    "runtime:init", "EABI", "_boot", "loop",  ".text",  "ROM"},
    {"CPU1", "object", "regulator",    "EABI", "loop",  "bias",  ".text",  "ROM"},
    {"CPU1", "member", "math:offset",  "EABI", "bias",  "",      ".const", "ROM"},
    {"CPU2", "entry",  "vector",       "EABI", "start", "_boot", ".text",  "ROM"},
    {"CPU2", "rts",    "runtime:init", "EABI", "_boot", "serve", ".text",  "ROM"},
    {"CPU2", "object", "bridge",       "EABI", "serve", "queue", ".text",  "ROM"},
    {"CPU2", "object", "buffer",       "EABI", "queue", "",      ".bss",   "RAM"}
};

static size_t definitions(const Unit *rows, size_t n, const char *core,
                          const char *name, size_t length)
{
    size_t found = 0;
    for (size_t i = 0; i < n; ++i) {
        const Unit *u = &rows[i];
        if (!strcmp(u->core, core) && strlen(u->defines) == length &&
            !memcmp(u->defines, name, length))
            ++found;
    }
    return found;
}

int review(const Unit *rows, size_t count, FILE *out)
{
    const char *cores[] = {"CPU1", "CPU2"};
    const char *roles[] = {"entry", "rts"};
    const char *space = " \t\r\n\v\f";
    int failed = 0;
    for (size_t c = 0; c < 2; ++c) {
        const char *core = cores[c];
        for (size_t r = 0; r < 2; ++r) {
            size_t total = 0;
            for (size_t i = 0; i < count; ++i)
                if (!strcmp(rows[i].core, core) && !strcmp(rows[i].role, roles[r]))
                    ++total;
            if (total != 1) {
                fprintf(out, "%s %s count=%zu\n", core, roles[r], total);
                failed = 1;
            }
        }
        /* Report a duplicate once, at the first definition in this image. */
        for (size_t i = 0; i < count; ++i) {
            const char *symbol = rows[i].defines;
            size_t len = strlen(symbol);
            if (!strcmp(rows[i].core, core) && !definitions(rows, i, core, symbol, len) &&
                definitions(rows, count, core, symbol, len) > 1) {
                fprintf(out, "%s duplicate %s\n", core, symbol);
                failed = 1;
            }
        }
        for (size_t i = 0; i < count; ++i) {
            const Unit *u = &rows[i];
            if (strcmp(u->core, core))
                continue;
            if (strcmp(u->abi, "EABI")) {
                fprintf(out, "%s %s abi=%s\n", core, u->unit, u->abi);
                failed = 1;
            }
            const char *p = u->needs;
            while (*p) {
                p += strspn(p, space);
                if (!*p)
                    break;
                size_t length = strcspn(p, space);
                if (!definitions(rows, count, core, p, length)) {
                    fprintf(out, "%s %s unresolved=", core, u->unit);
                    fwrite(p, 1, length, out);
                    fputc('\n', out);
                    failed = 1;
                }
                p += length;
            }
            if (!u->region[strspn(u->region, space)]) {
                fprintf(out, "%s %s unplaced=%s\n", core, u->unit, u->section);
                failed = 1;
            }
        }
    }
    for (size_t i = 0; i < count; ++i)
        if (strcmp(rows[i].core, cores[0]) && strcmp(rows[i].core, cores[1])) {
            fprintf(out, "unknown core=%s\n", rows[i].core);
            failed = 1;
        }
    if (!failed)
        fputs("PASS CPU1 CPU2 EABI inventories\n", out);
    return failed;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Unit rows[8];
    memcpy(rows, clean, sizeof rows);
    if (argc == 2 && !strcmp(argv[1], "--fault")) {
        rows[3].abi = "COFF";
        rows[5].needs = "_serve";
        rows[7].region = "";
    } else if (argc != 1) {
        return 2;
    }
    return review(rows, 8, stdout);
}
#endif
