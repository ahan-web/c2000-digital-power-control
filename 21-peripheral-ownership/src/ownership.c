#include "ownership.h"
#include <stdbool.h>
#include <string.h>

const Event ready[16] = {
    {SAMPLE, CPU1, PINS},   {SAMPLE, CPU1, CLOCK},
    {SAMPLE, CPU2, BOOT},   {SAMPLE, CPU2, BUFFER},
    {SAMPLE, CPU2, VECTOR}, {SAMPLE, CPU2, INIT},
    {SAMPLE, CPU2, ACCESS}, {SAMPLE, CPU2, IRQ},
    {NET, CPU1, PINS}, {NET, CPU1, CLOCK}, {NET, CM, BOOT},
    {NET, CM, BUFFER}, {NET, CM, INIT}, {NET, CM, ACCESS},
    {NET, CM, VECTOR}, {NET, CM, IRQ}
};

const Event race[19] = {
    {SAMPLE, CPU1, PINS},   {SAMPLE, CPU1, CLOCK},
    {SAMPLE, CPU2, BOOT},   {SAMPLE, CPU2, BUFFER},
    {SAMPLE, CPU2, VECTOR}, {SAMPLE, CPU2, INIT},
    {SAMPLE, CPU1, INIT},
    {SAMPLE, CPU2, ACCESS}, {SAMPLE, CPU2, IRQ},
    {NET, CPU1, PINS}, {NET, CPU1, CLOCK}, {NET, CM, BOOT},
    {NET, CM, ACCESS},
    {NET, CM, BUFFER}, {NET, CM, INIT}, {NET, CM, ACCESS},
    {NET, CM, IRQ},
    {NET, CM, VECTOR}, {NET, CM, IRQ}
};

int review(const Event *rows, size_t count, FILE *out)
{
    static const char *const resources[] = {"sample", "net"};
    static const char *const actors[] = {"CPU1", "CPU2", "CM"};
    static const char *const actions[] = {
        "boot", "pins", "clock", "buffer", "vector", "init", "access", "irq"
    };
    const Actor service[] = {CPU2, CM};
    bool seen[2][IRQ + 1] = {{false}};
    int failed = 0;
    for (size_t i = 0; i < count; ++i) {
        Event e = rows[i];
        Action a = e.action;
        if ((unsigned)e.resource > NET || (unsigned)e.actor > CM || (unsigned)a > IRQ) {
            fprintf(out, "INVALID event=%zu\n", i+1);
            return 1;
        }
        bool *ok = seen[e.resource];
        bool setup = a == PINS || a == CLOCK;
        Actor owner = setup ? CPU1 : service[e.resource];
        const char *reason = NULL;
        if (a == INIT && ok[INIT])
            reason = "duplicate init";
        else if (e.actor != owner)
            reason = "expected";
        else if (!setup && a != BOOT && !ok[BOOT])
            reason = "service core offline";
        else if (a == INIT && !(ok[PINS] && ok[CLOCK] && ok[BUFFER]))
            reason = "missing";
        else if ((a == ACCESS || a == IRQ) && !ok[INIT])
            reason = "before init";
        else if (a == IRQ && !ok[VECTOR])
            reason = "empty vector";

        if (!reason) {
            ok[a] = true;
            continue;
        }
        /* Rejected actions do not grant readiness. Keep earlier diagnostics. */
        failed = 1;
        fprintf(out, "%zu %s %s %s", i+1, resources[e.resource], actors[e.actor], reason);
        if (!strcmp(reason, "expected"))
            fprintf(out, " %s for %s", actors[owner], actions[a]);
        if (!strcmp(reason, "missing")) {
            const Action required[] = {BUFFER, CLOCK, PINS};
            char separator = ' ';
            for (size_t j = 0; j < 3; ++j) {
                if (!ok[required[j]]) {
                    fprintf(out, "%c%s", separator, actions[required[j]]);
                    separator = ',';
                }
            }
        }
        fputc('\n', out);
    }
    for (int r = SAMPLE; r <= NET; ++r) {
        if (!seen[r][ACCESS] || !seen[r][IRQ]) {
            fprintf(out, "%s incomplete service\n", resources[r]);
            failed = 1;
        }
    }
    if (!failed)
        fputs("PASS sample=CPU2 net=CM\n", out);
    return failed;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    if (argc == 1)
        return review(ready, 16, stdout);
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        return review(race, 19, stdout);
    return 2;
}
#endif
