#include "window.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

const Record normal[2][4] = {
    {
        {0, 1, 1, RECORD, 2, 5, 0, 0, 0, 1, 0, "-", false},
        {1, 1, 1, RECORD, 3, 5, 1, 0, 0, 1, 0, "-", false},
        {2, 1, 1, RECORD, 7, 6, 1, 1, 0, 1, 0, "-", false},
        {3, 1, 1, RECORD, 6, 9, 1, 1, 1, 0, 0, "STOP", false}
    }, {
        {0, 1, 1, RECORD, 2, 5, 0, 0, 0, 1, 0, "-", false},
        {1, 1, 1, RECORD, 2, 8, 0, 0, 0, 1, 0, "-", false},
        {2, 1, 1, RECORD, 6, 9, 0, 0, 1, 0, 0, "-", false},
        {3, 1, 1, RECORD, 3, 7, 0, 0, 1, 0, 0, "STOP", false}
    }
};

static bool terminal(const char *s)
{
    const char *space = " \t\r\n\v\f";
    if (!s)
        return false;
    s += strspn(s, space);
    if (*s == '-')
        return s[1 + strspn(s + 1, space)] != '\0';
    return *s != '\0';
}

static const char *validate(const Record *rows, size_t count)
{
    if (!rows || !count)
        return "no records";
    bool bad_status = false, gap = false, display = false;
    bool unsynced = false, clipped = false, misplaced = false;
    bool bad_source = false;
    for (size_t i = 0; i < count; ++i) {
        const Record *r = &rows[i];
        if (r->invalid_number)
            return "invalid numeric field";
        bad_status |= r->trip > 1 || r->gate > 1 || r->halt > 1;
        gap |= r->slot != i;
        bad_source |= r->source != RECORD && r->source != DISPLAY;
        display |= r->source == DISPLAY;
        unsynced |= r->sync != 1;
        clipped |= r->in_range != 1;
        if (i < count - 1)
            misplaced |= !r->final || strcmp(r->final, "-") != 0;
    }
    if (bad_status)
        return "invalid status bit";
    if (gap)
        return "gap or reorder";
    if (bad_source)
        return "invalid source";
    if (display)
        return "display-only evidence";
    if (unsynced)
        return "clock alignment unknown";
    if (clipped)
        return "sensor out of range";
    if (misplaced || !terminal(rows[count - 1].final))
        return "missing or misplaced terminal marker";
    return NULL;
}

Finding first(const Record *window, size_t count)
{
    const char *problem = validate(window, count);
    if (problem)
        return (Finding){UNKNOWN, 0, problem};

    for (size_t i = 0; i < count; ++i) {
        const Record *r = &window[i];
        /* Two comparisons also cover INT32_MIN without negating it. */
        bool current = r->current >= 6 || r->current <= -6;
        bool voltage = r->voltage >= 8;
        if (current && voltage)
            return (Finding){TIE, r->slot, NULL};
        if (current || voltage)
            return (Finding){current ? CURRENT : VOLTAGE, r->slot, NULL};
    }
    return (Finding){NONE, 0, NULL};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Record cases[2][4];
    memcpy(cases, normal, sizeof cases);
    if (argc == 2 && strcmp(argv[1], "--fault") == 0)
        cases[0][2].in_range = 0;
    else if (argc != 1)
        return 2;

    int failed = 0;
    for (size_t i = 0; i < 2; ++i) {
        Finding f = first(cases[i], 4);
        char name = "AB"[i];
        const char *marker = cases[i][3].final;
        printf("%c final=%s first=", name, marker ? marker : "(missing)");
        if (f.problem) {
            puts("unknown");
            printf("FAIL %c %s\n", name, f.problem);
            failed = 1;
        } else if (f.hit == NONE) {
            puts("none in window");
        } else {
            const char *label = f.hit == TIE ? "I+V" : f.hit == CURRENT ? "I" : "V";
            printf("%s@%" PRIu32 "\n", label, f.slot);
        }
    }
    if (!failed)
        puts("PASS");
    return failed;
}
#endif
