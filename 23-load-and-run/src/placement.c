#include "placement.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

const struct trace example = {
    .selected = MIXED, .claimed = MIXED,
    .maps = {
        [MIXED] = {{800, 800, 8, FLASH}, {840, 120, 12, RAM}, {860, 140, 4, RAM}},
        [DEBUG] = {[LOOP] = {120, 120, 12, RAM}}
    },
    .events = {
        {.kind = SAMPLE, .pc = 802},
        {.kind = COPY, .section = LOOP, .source = 840, .destination = 120, .length = 12},
        {.kind = SAMPLE, .pc = 126}
    },
    .count = 3, .section = LOOP, .memory = RAM, .pc = 126
};

const char *audit(const struct trace *t)
{
    if (t->selected != MIXED && t->selected != DEBUG)
        return "unknown build";
    if (t->claimed != t->selected)
        return "claim names an inactive build";
    if (t->section == ALL)
        return "samples cannot establish whole-image execution";
    if (t->count > sizeof t->events / sizeof t->events[0])
        return "trace too long";

    const struct mapping *map = t->maps[t->selected];
    for (enum section s = ENTRY; s < ALL; ++s) {
        if (map[s].length && (map[s].length - 1 > UINT32_MAX - map[s].run ||
                              map[s].length - 1 > UINT32_MAX - map[s].load))
            return "mapping exceeds slot space";
    }
    bool copied[ALL] = {false}, seen = false;
    for (size_t i = 0; i < t->count; ++i) {
        const struct event *e = &t->events[i];
        if (e->kind == COPY) {
            if ((unsigned)e->section >= ALL)
                return "unknown section";
            const struct mapping *m = &map[e->section];
            if (!m->length || m->load != e->source || m->run != e->destination ||
                m->length != e->length)
                return "incomplete or misdirected copy";
            copied[e->section] = true;
            continue;
        }
        if (e->kind != SAMPLE)
            return "unknown event";
        enum section hit = ALL;
        for (enum section s = ENTRY; s < ALL; ++s) {
            /* Offset comparison keeps the exclusive end from wrapping. */
            if (e->pc >= map[s].run && e->pc - map[s].run < map[s].length) {
                if (hit != ALL)
                    return "ambiguous run range";
                hit = s;
            }
        }
        if (hit == ALL)
            return "outside run ranges";
        if (map[hit].load != map[hit].run && !copied[hit])
            return "sample before copy";
        if (hit == t->section && map[hit].memory == t->memory && e->pc == t->pc)
            seen = true;
    }
    return seen ? NULL : "no matching sample for claim";
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    struct trace t = example;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        t.claimed = DEBUG;
    else if (argc == 2 && !strcmp(argv[1], "whole"))
        t.section = ALL;
    else if (argc != 1)
        return 2;

    const char *error = audit(&t);
    const char *selected = t.selected == MIXED ? "mixed" : "debug";
    if (error) {
        if (t.claimed != t.selected)
            printf("FAIL selected=%s claimed=%s\n", selected, t.claimed == MIXED ? "mixed" : "debug");
        else
            printf("FAIL %s\n", error);
        return 1;
    }
    const char *names[] = {"entry", "loop", "helper"};
    printf("PASS selected=%s %s@%s pc=%lu\n", selected,
           names[t.section], t.memory == RAM ? "ram" : "flash", (unsigned long)t.pc);
    return 0;
}
#endif
