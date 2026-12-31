#include "startup.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

const char *check(const Event *events, size_t length, uint32_t expected)
{
    if (!events && length)
        return "unexpected event";
    static const char *const stale[] = {
        "stale link", "stale copy", "stale owner", "stale boot",
        "stale register", "stale ready", "stale enable", "stale consume"
    };
    bool linked[2][2] = {{false}}, copied[2][2] = {{false}};
    bool owners[2] = {false}, booted = false, ready = false;
    bool registered = false, enabled = false, consumed = false;
    for (size_t i = 0; i < length; ++i) {
        Event e = events[i];
        if ((unsigned)e.action > CONSUME || (unsigned)e.core > CPU2)
            return "unexpected event";
        if (e.epoch != expected)
            return stale[e.action];
        bool local = e.core == CPU1 && e.item == LOOP;
        switch (e.action) {
        case LINK:
        case COPY:
            if (e.item != LOOP && e.item != HOST)
                return "unexpected event";
            if (e.action == LINK)
                linked[e.core][e.item] = true;
            else if (!linked[e.core][e.item])
                return e.item == LOOP ? "missing run section for loop" :
                                        "missing run section for host";
            else
                copied[e.core][e.item] = true;
            break;
        case OWNER:
            if (e.item != PWM)
                return "unexpected event";
            owners[e.core] = true;
            if (owners[CPU1] && owners[CPU2])
                return "conflicting PWM owners";
            break;
        case BOOT:
            if (e.core != CPU1 || e.item != PEER)
                return "unexpected event";
            booted = true;
            break;
        case REGISTER:
            if (!local)
                return "unexpected event";
            registered = true;
            break;
        case READY:
            if (e.core != CPU2 || e.item != HOST)
                return "unexpected event";
            if (!booted || !copied[CPU2][HOST])
                return "peer not initialized";
            ready = true;
            break;
        case ENABLE:
            if (!local)
                return "unexpected event";
            if (!registered || !copied[CPU1][LOOP] || !owners[CPU1])
                return "loop prerequisites missing";
            enabled = true;
            break;
        case CONSUME:
            if (!local)
                return "unexpected event";
            if (!ready)
                return "peer not ready";
            if (!enabled)
                return registered ? "registered only" : "loop not registered";
            consumed = true;
            break;
        }
    }
    return consumed ? NULL : "no consumption";
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    const uint32_t expected = 7;
    Event trace[11] = {
        {LINK,CPU1,LOOP,7}, {LINK,CPU2,HOST,7},
        {COPY,CPU1,LOOP,7}, {COPY,CPU2,HOST,7},
        {OWNER,CPU1,PWM,7}, {BOOT,CPU1,PEER,7},
        {REGISTER,CPU1,LOOP,7}, {READY,CPU2,HOST,7},
        {ENABLE,CPU1,LOOP,7}, {CONSUME,CPU1,LOOP,7}
    };
    size_t start = 0, length = 10;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        trace[7].epoch = 6;
    else if (argc == 2 && !strcmp(argv[1], "--missing")) {
        start = 1;
        --length;
    } else if (argc == 2 && !strcmp(argv[1], "--registered")) {
        trace[8] = trace[9];
        --length;
    } else if (argc == 2 && !strcmp(argv[1], "--conflict")) {
        memmove(trace + 6, trace + 5, 5 * sizeof *trace);
        trace[5] = (Event){OWNER,CPU2,PWM,7};
        ++length;
    } else if (argc != 1)
        return 2;
    const char *issue = check(trace + start, length, expected);
    printf("epoch=%" PRIu32 " %s%s\n", expected, issue ? "FAIL " : "PASS ",
           issue ? issue : "consumption allowed");
    return issue != NULL;
}
#endif
