# Admit complete events before changing state

Digital Power Control on the TMS320F28377D · Part 13

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host lab

[Source](src/stream.c) · [Types](src/stream.h) · [Tests](tests/test_stream.c)

Feed ASCII spans without retaining the caller’s buffer. Keep the partial frame and record both accepted commands and damage across read boundaries.

Run from this directory. The C example embeds synthetic inputs and needs no Python or SDK.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-13.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

Expect `PA,PB,GO` and `PASS complete frames`. The damaged reads still admit `PB,GO` and report `FAIL truncated,checksum`. The example and tests exit 0 on success. The final command intentionally exits 1.

Commands and errors matched Python for both fixtures as supplied, joined, character by character and at every single cut. The C tests check regrouping. Each log holds 16 entries and overflow stops parsing. This ASCII host model assumes one character per input element. A C28x port must handle 16-bit addressable units and unpack wire octets explicitly.

## Run locally

Use Python 3.8 or later with the standard library. Run each command separately from this directory. All inputs are synthetic. No hardware is involved.

Each ASCII CSV row is one read. Join the rows without separators. In a frame such as `~2PB92!`, the digit counts letters and the uppercase sum covers the body modulo 256. The fictional vocabulary is PA, PB and GO. A new marker abandons any unfinished frame. The command compares chunked, combined and character-at-a-time parsing. The tests also check the expected sequence independently.

Damage must leave PB and GO visible while rejecting a partial frame and a frame with an incorrect sum. An accepted label only enters a list. No socket, authorization, command execution, device protocol or timeout is simulated.

## Replays

### Reads · exit 0

```sh
python3 -B src/stream.py fixtures/reads.csv
```

```text
reads=3 accepted=PA,PB,GO
PASS same order
```

### Damage · exit 1

```sh
python3 -B src/stream.py fixtures/damage.csv
```

```text
reads=3 accepted=PB,GO
FAIL truncated,checksum
```

## Unit tests

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 10 tests and `OK`. A deliberate replay failure is a successful test when the expected reason matches.
