#include "response.h"
#include <string.h>

const Observation sequence[14] = {
    { 0, START,  1, 0, RUN,    CLEAR,   1},
    { 1, PAUSE,  0, 0, PAUSED, CLEAR,   0},
    { 2, RESUME, 1, 0, RUN,    CLEAR,   1},
    { 3, FINISH, 1, 0, IDLE,   CLEAR,   0},
    { 4, START,  1, 0, RUN,    CLEAR,   1},
    { 5, FINISH, 0, 1, LOCKED, CURRENT, 0},
    { 6, RESET,  0, 1, LOCKED, CURRENT, 0},
    { 7, RESET,  0, 0, LOCKED, CURRENT, 0},
    { 8, START,  1, 0, LOCKED, CURRENT, 0},
    { 9, RESET,  1, 0, IDLE,   CLEAR,   0},
    {10, START,  1, 0, RUN,    CLEAR,   1},
    {11, NONE,   0, 0, RUN,    CLEAR,   1},
    {12, NONE,   0, 0, RUN,    CLEAR,   1},
    {13, NONE,   0, 0, LOCKED, SILENCE, 0}
};

int replay(const Observation *rows, size_t count, FILE *out)
{
    static const char *const phases[] = {"idle", "run", "paused", "locked"};
    static const char *const causes[] = {"-", "current", "silence"};
    enum { WINDOW = 32 };
    Cause first[WINDOW] = {CLEAR}, cause = CLEAR;
    Phase phase = IDLE;
    size_t age = 3; /* No heartbeat yet. Saturate at expiry. */
    size_t t;
    if (!count || count > WINDOW) {
        fputs("INVALID window\n", out);
        return 1;
    }
    for (t = 0; t < count; ++t) {
        const Observation r = rows[t];
        if (r.tick != t || (unsigned)r.request > RESET || r.beat > 1 ||
            r.oc > 1 || r.permit > 1 || (unsigned)r.phase > LOCKED ||
            (unsigned)r.cause > SILENCE) {
            fprintf(out, "INVALID tick=%zu\n", t);
            return 1;
        }
        if (r.beat)
            age = 0;
        else if (age < 3)
            ++age;
        Cause fault = r.oc ? CURRENT : age >= 3 ? SILENCE : CLEAR;
        if (fault != CLEAR) {
            if (phase != LOCKED)
                first[t] = cause = fault;
            phase = LOCKED;
        } else if (phase == LOCKED) {
            if (r.request == RESET) {
                phase = IDLE;
                cause = CLEAR;
            }
        } else if (r.request == FINISH) {
            phase = IDLE;
        } else if (phase == RUN && r.request == PAUSE) {
            phase = PAUSED;
        } else if ((phase == IDLE && r.request == START) ||
                   (phase == PAUSED && r.request == RESUME)) {
            phase = RUN;
        }

        /* Observations never drive the next state. Check cause first. */
        if (r.cause != cause)
            fprintf(out, "FAIL tick=%zu cause expected=%s observed=%s", t,
                    causes[cause], causes[r.cause]);
        else if (r.phase != phase)
            fprintf(out, "FAIL tick=%zu phase expected=%s observed=%s", t,
                    phases[phase], phases[r.phase]);
        else if (r.permit != (phase == RUN))
            fprintf(out, "FAIL tick=%zu permit expected=%d observed=%u", t,
                    phase == RUN, (unsigned)r.permit);
        else
            continue;
        break;
    }
    if (t == count)
        fprintf(out, "PASS ticks=%zu", count);
    fputs(" first=", out);
    int any = 0;
    for (size_t i = 0; i < count; ++i) {
        if (first[i] != CLEAR) {
            fprintf(out, "%s%s@%zu", any ? "," : "", causes[first[i]], i);
            any = 1;
        }
    }
    if (!any)
        fputc('-', out);
    if (t == count)
        fprintf(out, " end=%s", phases[phase]);
    fputc('\n', out);
    return t != count;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Observation trace[14];
    memcpy(trace, sequence, sizeof trace);
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        trace[5].permit = 1;
    else if (argc != 1)
        return 2;
    return replay(trace, 14, stdout);
}
#endif
