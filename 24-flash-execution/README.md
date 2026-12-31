# 24 · Check the reads during a flash operation

[English article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## Host C11 lab · Check data reads as well as code

[Source](src/window.c) · [Types](src/window.h) · [Tests](tests/test_window.c)

Every listed read during the busy interval must use RAM, even when the other bank is idle. Move the table read from tick 7 to tick 9 in the fault case. The ready tick is outside the busy interval, so the same bank read now passes.

Run this block here on a Unix-like host with a C11 compiler providing `int64_t` and `uint32_t`. The C program embeds the synthetic inputs as typed records. Python reads the editable fixtures separately.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-24.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"             # exit 0, busy=[3,9) verified=2 words32
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"        # silent on success, exit 0
    "$out/lab" --fault     # exit 1, tick=7 table reads busy bank A
)
```

All five Python cases are covered. Use `--fault` for constant or pass `owners`, `early` or `mismatch`. The model holds eight reads and two comparison words per array. Each word has 32 bits. Counting C28x 16-bit addressable units as words would double the declared length. This checks records only and performs no flash operations.

## Python exercise

A and B label CPU1 and CPU2 private banks in this synthetic example. `pump` lists declared holders throughout one operation. The clock and ECC flags represent external reviews. `issued` and `status_ok` are command acceptance and final status. Every row of `reads` gives an invented tick, writer-side role and region. The model requires RAM for all listed reads from issue inclusive to ready exclusive, with evidence for api, caller and wait. It checks strict event order and compares every unsigned 32-bit value, requiring both arrays to cover `count32`. There is no independent reference for the complete image length. Shortening both arrays and the count together can still pass.

Move the table read in a copy of `constant.json` to tick 9. That read falls outside the interval. Keep the tick at 7 and change only its region to ram for a different way to restore the evidence. Neither edit measures hardware timing.

## Reproduce locally

Run each command separately in this folder with Python 3.8 or newer. Only the standard library is used. All input is local JSON. The first case should exit 0. Each deliberate defect should exit 1 with the line shown below its command.

```sh
python3 -B src/window.py fixtures/clear.json
# PASS CPU1 bank=A busy=[3,9) verified=2 words32

python3 -B src/window.py fixtures/constant.json
# FAIL tick=7 table reads busy bank A

python3 -B src/window.py fixtures/owners.json
# FAIL pump must belong to writer alone

python3 -B src/window.py fixtures/early.json
# FAIL require issue < ready < verify < accept

python3 -B src/window.py fixtures/mismatch.json
# FAIL word[1] expected=81 read=80

python3 -B -m unittest discover -s tests -v
# 8 tests, OK (exit 0)
```

## Scope

This assumes a complete declared access table, a fixed holder and one abstract interval. It cannot find omitted interrupt paths, simulate ECC, validate timing or alignment, or inspect another bus master. The input words are invented comparison data. No board access or firmware writes are involved.
