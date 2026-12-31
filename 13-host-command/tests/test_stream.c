#include "stream.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void check(Parser p, bool damage)
{
    assert(finish(&p) == !damage && !p.full);
    assert(p.accepted == (damage ? 2u : 3u));
    if (damage) {
        assert(p.rejected == 2 && p.errors[0] == TRUNCATED && p.errors[1] == CHECKSUM);
    } else assert(p.events[0] == PA);
    assert(p.events[p.accepted - 2] == PB && p.events[p.accepted - 1] == GO);
}

static void cuts(const char *data, bool damage)
{
    size_t n = strlen(data);
    for (size_t i = 0; i <= n; ++i) {
        Parser p = {0};
        feed(&p, data, i);
        feed(&p, data + i, n - i);
        check(p, damage);
    }
    Parser p = {0};
    for (size_t i = 0; i < n; ++i) feed(&p, data + i, 1);
    check(p, damage);
}

static void error(const char *data, Damage expected)
{
    Parser p = {0};
    feed(&p, data, strlen(data));
    assert(!finish(&p) && p.rejected == 1 && p.errors[0] == expected && !p.accepted);
}

int main(void)
{
    cuts("~2PA91!~2PB92!~2GO96!", false);
    cuts("~2P~2PA92!~2PB92!~2GO96!", true);
    Parser p = {0};
    feed(&p, "~2P", 3);
    assert(p.accepted == 0);
    feed(&p, "A91!~2PB92!~2", 13);
    assert(p.accepted == 2);
    feed(&p, "GO96!", 5);
    check(p, false);
    error("", EMPTY);
    error("~2PB92", TRUNCATED);
    error("~3PB92!", LENGTH);
    error("~!", LENGTH);
    error("~2BP92!", UNKNOWN);
    error("~9AAAAAAAAA49!", UNKNOWN);  /* 9 * 65 modulo 256 */
    const char recovery[] = "~xxxxxxxxxxxxxx~2PA91!y";
    p = (Parser){0};
    feed(&p, recovery, sizeof recovery - 1);
    assert(!finish(&p) && p.accepted == 1 && p.events[0] == PA);
    assert(p.rejected == 3 && p.errors[0] == OVERSIZE &&
           p.errors[1] == NOISE && p.errors[2] == NOISE);
    p = (Parser){0};
    for (int i = 0; i < LOG_CAP; ++i) feed(&p, "~2GO96!", 7);
    assert(p.accepted == LOG_CAP && p.events[1] == GO && !p.full);
    feed(&p, "~2GO96!", 7);
    assert(p.full && !finish(&p) && p.accepted == LOG_CAP);
    p = (Parser){0};
    for (int i = 0; i < LOG_CAP; ++i) feed(&p, "~!", 2);
    assert(p.rejected == LOG_CAP && !p.full && p.errors[LOG_CAP - 1] == LENGTH);
    feed(&p, "~!~2PA91!", 9);
    assert(p.full && !finish(&p) && p.rejected == LOG_CAP && !p.accepted);
    puts("PASS stream tests");
    return 0;
}
