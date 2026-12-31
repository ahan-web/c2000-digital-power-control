#include "decode.h"
#include <assert.h>

static int32_t valid_count(const int32_t *words, enum fault mode)
{
    struct decoded d = decode(words, 2, mode);
    assert(d.error == OK);
    return d.count;
}

int main(void)
{
    for (int32_t value = -131072; value <= 131071; ++value) {
        int32_t code = value < 0 ? value + 262144 : value;
        int32_t pair[] = {0xA000 + code / 65536, code % 65536};
        struct decoded d = decode(pair, 2, CLEAN);
        assert(d.error == OK && d.count == value);
    }
    int32_t words[] = {0xA000, 0};
    assert(decode(words, 2, (enum fault)99).error == INVALID_MODE);
    assert(decode(NULL, 2, CLEAN).error == LENGTH_OR_WIDTH);
    assert(decode(words, 1, CLEAN).error == LENGTH_OR_WIDTH);
    for (int i = 0; i < 4; ++i) {
        words[1] = i;
        assert(valid_count(words, TRUNCATE) == 0);
        assert(valid_count(words, SHIFT) == i / 2);
    }
    words[1] = 65536;
    assert(decode(words, 2, CLEAN).error == LENGTH_OR_WIDTH);
    words[1] = -1;
    assert(decode(words, 2, CLEAN).error == LENGTH_OR_WIDTH);
    words[1] = 0;
    words[0] = 65536;
    assert(decode(words, 2, CLEAN).error == LENGTH_OR_WIDTH);
    words[0] = 0xB000;
    assert(decode(words, 2, CLEAN).error == STATUS);
    words[0] = 0xA004;
    assert(decode(words, 2, CLEAN).error == PADDING);
    words[0] = 0xA002;
    assert(valid_count(words, OFFSET) == 0);
    assert(valid_count(words, SHIFT) == 65536);
    assert(decode(words, 2, SWAP).error == STATUS);
    words[0] = 0xA003;
    words[1] = 0xFFFF;
    assert(valid_count(words, TRUNCATE) == -4);
    words[0] = 0xA000;
    words[1] = 0xA001;
    assert(valid_count(words, CLEAN) == 40961);
    assert(valid_count(words, SWAP) == 106496);
    return 0;
}
