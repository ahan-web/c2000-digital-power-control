#include "response.h"
#include <assert.h>
#include <string.h>

static void check(const Observation *rows, size_t count, int status, const char *expected)
{
    FILE *out = tmpfile();
    char line[256];
    assert(out && replay(rows, count, out) == status);
    rewind(out);
    assert(fgets(line, sizeof line, out) && !strcmp(line, expected));
    assert(fgetc(out) == EOF && feof(out));
    fclose(out);
}

int main(void)
{
    Observation r[14];
    const char *pass = "PASS ticks=14 first=current@5,silence@13 end=locked\n";
    memcpy(r, sequence, sizeof r);
    check(r, 14, 0, pass);
    r[5].permit = 1;
    check(r, 14, 1, "FAIL tick=5 permit expected=0 observed=1 first=current@5\n");
    r[5] = sequence[5];
    r[7].cause = SILENCE;
    check(r, 14, 1, "FAIL tick=7 cause expected=current observed=silence first=current@5\n");
    r[7] = sequence[7];
    r[8] = (Observation){8, START, 1, 0, RUN, CLEAR, 1};
    check(r, 14, 1, "FAIL tick=8 cause expected=current observed=- first=current@5\n");
    r[8] = sequence[8];
    r[9].permit = 1;
    check(r, 14, 1, "FAIL tick=9 permit expected=0 observed=1 first=current@5\n");
    r[9] = sequence[9];
    r[11].request = RESET;
    check(r, 14, 0, pass);
    r[13].oc = 1;
    r[13].cause = CURRENT;
    check(r, 14, 0, "PASS ticks=14 first=current@5,current@13 end=locked\n");
    r[13] = (Observation){13, NONE, 1, 0, RUN, CLEAR, 1};
    check(r, 14, 0, "PASS ticks=14 first=current@5 end=run\n");
    r[4].request = RESUME;
    check(r, 14, 1, "FAIL tick=4 phase expected=idle observed=run first=-\n");
    r[2].tick = 3;
    check(r, 14, 1, "INVALID tick=2\n");
    r[0] = (Observation){0, START, 0, 0, LOCKED, SILENCE, 0};
    check(r, 1, 0, "PASS ticks=1 first=silence@0 end=locked\n");
    check(NULL, 0, 1, "INVALID window\n");
    Observation window[33] = {0};
    for (int i = 0; i < 32; ++i)
        window[i] = (Observation){i, NONE, 1, 0, IDLE, CLEAR, 0};
    check(window, 32, 0, "PASS ticks=32 first=- end=idle\n");
    check(window, 33, 1, "INVALID window\n");
    return 0;
}
