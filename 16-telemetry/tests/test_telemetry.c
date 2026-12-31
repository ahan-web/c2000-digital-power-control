#include "telemetry.h"
#include <assert.h>
#include <string.h>

static void check(const Interval *rows, size_t n, int status, const char *detail)
{
    FILE *out = tmpfile();
    char line[256];
    assert(out && audit(rows, n, out) == status);
    rewind(out);
    assert(fgets(line, sizeof line, out));
    line[strcspn(line, "\n")] = 0;
    assert(!strcmp(line, detail));
    assert(fgetc(out) == EOF && feof(out));
    fclose(out);
}

int main(void)
{
    Interval r[4];
    memcpy(r, square, sizeof r);
    check(r, 4, 0, "peak_A=0/0.000 lost=0 full=4C,32J hold=4C,32J fixed=4C,32J PASS");
    r[1].sent = 0;
    check(r, 4, 1, "peak_A=0/0.000 lost=1 full=4C,32J hold=4C,32J fixed=1C,8J FAIL fixed-bias");
    r[1].voltage_v = 9;
    check(r, 4, 1, "peak_A=0/0.000 lost=1 full=4C,35J hold=4C,32J fixed=1C,8J FAIL hold-bias fixed-bias");
    r[0].target_a = r[0].feedback_a = r[1].target_a = r[1].feedback_a = 0;
    check(r, 4, 0, "peak_A=0/0.000 lost=1 full=-2C,-16J hold=-2C,-16J fixed=-2C,-16J PASS");
    memcpy(r, square, sizeof r);
    r[2].sent = 0;
    check(r, 4, 1, "peak_A=0/0.000 lost=1 full=4C,32J hold=8C,64J fixed=5C,40J FAIL hold-bias fixed-bias");
    r[2].sent = 1;
    const int16_t smooth[] = {4, 2, 0, -2};
    for (int i = 0; i < 4; ++i)
        r[i].feedback_a = smooth[i];
    check(r, 4, 1, "peak_A=1/0.250 lost=0 full=4C,32J hold=4C,32J fixed=4C,32J FAIL hidden-error");
    r[1].start_s = 0;
    check(r, 4, 1, "INVALID interval=1");
    r[0].sent = 0;
    check(r, 4, 1, "INVALID window or first report");

    const int16_t values[20] = {1, -1, 0, -1, 0, 1, 0, 1};
    Interval edge[20];
    for (int i = 0; i < 20; ++i)
        edge[i] = (Interval){i, i+1, 0, values[i], 8, 1};
    check(edge, 8, 1, "peak_A=1/0.300 lost=0 full=1C,8J hold=1C,8J fixed=1C,8J FAIL tracking-error");
    check(edge, 20, 1, "peak_A=1/0.300 lost=0 full=1C,8J hold=1C,8J fixed=1C,8J FAIL tracking-error");
    check(edge, 21, 1, "INVALID window or first report");
    /* Without reseeding, the second +1 A error would push the display over 0.30 A. */
    Interval step[] = {{0, 1, 0, 1, 8, 1}, {1, 2, 2, 3, 8, 1}};
    check(step, 2, 1, "peak_A=1/0.250 lost=0 full=4C,32J hold=4C,32J fixed=4C,32J FAIL hidden-error");
    Interval wide = {INT32_MIN, INT32_MAX, INT16_MAX, INT16_MIN, INT16_MIN, 1};
    check(&wide, 1, 1, "peak_A=65535/16383.750 lost=0 "
          "full=-140737488322560C,4611686017353646080J "
          "hold=-140737488322560C,4611686017353646080J "
          "fixed=-32768C,1073741824J FAIL tracking-error fixed-bias");
    return 0;
}
