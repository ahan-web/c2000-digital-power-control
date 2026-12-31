#include "stream.h"
#include <stdio.h>
#include <string.h>

static void reject(Parser *p, Damage why)
{
    if (p->rejected == LOG_CAP) p->full = true;
    else p->errors[p->rejected++] = why;
}

static void admit(Parser *p)
{
    static const char hex[] = "0123456789ABCDEF";
    if (p->used < 5 || p->frame[1] != '0' + (int)(p->used - 4)) {
        reject(p, LENGTH);
        return;
    }
    size_t n = p->used - 4;
    const char *body = p->frame + 2;
    unsigned sum = 0;
    for (size_t i = 0; i < n; ++i) sum = (sum + (unsigned char)body[i]) % 256;
    if (body[n] != hex[sum / 16] || body[n + 1] != hex[sum % 16]) {
        reject(p, CHECKSUM);
        return;
    }
    Command cmd;
    if (n == 2 && !memcmp(body, "PA", 2)) cmd = PA;
    else if (n == 2 && !memcmp(body, "PB", 2)) cmd = PB;
    else if (n == 2 && !memcmp(body, "GO", 2)) cmd = GO;
    else {
        reject(p, UNKNOWN);
        return;
    }
    if (p->accepted == LOG_CAP) p->full = true;
    else p->events[p->accepted++] = cmd;
}

void feed(Parser *p, const char *chunk, size_t length)
{
    for (size_t i = 0; i < length && !p->full; ++i) {
        char ch = chunk[i];
        if (ch == '~') {
            if (p->used) reject(p, TRUNCATED);
            p->noise = false;
            p->frame[0] = ch;
            p->used = 1;
        } else if (!p->used) {
            if (!p->noise) reject(p, NOISE);
            p->noise = true;
        } else if (ch == '!') {
            admit(p);
            p->used = 0;
        } else if (p->used == sizeof p->frame) {
            reject(p, OVERSIZE);
            p->used = 0;
        } else {
            p->frame[p->used++] = ch;
        }
    }
}

bool finish(Parser *p)
{
    if (p->used && !p->full) reject(p, TRUNCATED);
    if (!p->accepted && !p->rejected) reject(p, EMPTY);
    return !p->full && !p->rejected;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    const char *clean[] = {"~2P", "A91!~2PB92!~2", "GO96!"};
    const char *damage[] = {"~2P", "~2PA92!~2PB", "92!~2GO96!"};
    const char *names[] = {"PA", "PB", "GO"};
    const char *errors[] = {"truncated", "noise", "length", "checksum",
                            "unknown", "oversize", "empty"};
    bool fault = argc == 2 && !strcmp(argv[1], "--fault");
    if (argc != 1 && !fault) return 2;
    Parser parser = {0};
    for (int i = 0; i < 3; ++i) {
        const char *part = fault ? damage[i] : clean[i];
        feed(&parser, part, strlen(part));
    }
    bool ok = finish(&parser);
    printf("reads=3 accepted=");
    for (size_t i = 0; i < parser.accepted; ++i)
        printf("%s%s", i ? "," : "", names[parser.events[i]]);
    if (parser.full) puts("\nFAIL log full");
    else if (!ok) {
        printf("\nFAIL ");
        for (size_t i = 0; i < parser.rejected; ++i)
            printf("%s%s", i ? "," : "", errors[parser.errors[i]]);
        putchar('\n');
    } else puts("\nPASS complete frames");
    return !ok;
}
#endif
