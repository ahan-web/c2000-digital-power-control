# Publish one coherent reference at adoption

Digital Power Control on the TMS320F28377D · Part 15

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

Compare the [late rewrite](#late-rewrite--exit-1) with the [snapshot](#late-snapshot--exit-0) on the same [synthetic input](fixtures/late.csv). Both load `B/CC/6` at t=10. The [C test](tests/test_reference.c) catches the stale read at t=6 before a later repair hides it. Even with a correct snapshot, [the load at t=7 can retain the previous target](#missed-snapshot--exit-1). These are virtual ticks.

## C11 host lab

[Source](src/reference.c) · [Types](src/reference.h) · [Tests](tests/test_reference.c)

Replay the same delayed write under two policies. Compare the step, mode and signed target at both reads and loads. Keep the first mismatch even if the last load agrees.

Run from this directory. The C example embeds synthetic inputs and needs no Python or SDK.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-15.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

Expect `PASS both ticks agree` under snapshot publication. Allowing a retired writer under rewrite gives `FAIL first mismatch t=6 read=A/REST/0`. The example and tests exit 0 on success. The final command intentionally exits 1.

All four typed traces under both policies matched Python on read and load tuples, first mismatch and missing adoption. The fixed sequence uses one-character steps, CC or REST, and 32-bit integer targets. Host structure copies assume coherent publication. They establish no C28x atomicity or PWM timing.

## Run locally

Use Python 3.8 or later with the standard library. Run each command separately from this directory. All inputs are synthetic. No hardware is involved.

Replay one fixed transition. Rows give virtual time, event, step, mode and an integer target. Positive current enters the positive battery terminal. Units are arbitrary. A and B label steps. File order breaks ties. A dash omits data. HOLD in the step column of a load retains the last active tag. The rest state seeds that tag. Times order events, with no deadline inference from the spacing.

The request supplies the expected tuple. Acceptance, receipt and adoption are independent observations. Each read stages the working tuple for a modeled load. The rewrite policy allows delayed writes and restores the procedure target at repair. The snapshot policy only publishes at adoption, so a retired write has no effect. Both require the full sequence and compare both reads and loads exactly. A missing observation is inconclusive and exits 1.

The checker trusts the CSV schema and event labels. It models no actual PWM values, plant, measured current, cancellation, concurrency primitives or timing guarantees.

## Replays

### Clean rewrite · exit 0

```sh
python3 -B src/reference.py fixtures/clean.csv rewrite
```

```text
t=6 read=B/CC/6 | t=7 load=B/CC/6 | t=9 read=B/CC/6 | t=10 load=B/CC/6
PASS both ticks agree
```

### Late rewrite · exit 1

```sh
python3 -B src/reference.py fixtures/late.csv rewrite
```

```text
t=6 read=A/REST/0 | t=7 load=A/REST/0 | t=9 read=B/CC/6 | t=10 load=B/CC/6
FAIL t=6 read saw A/REST/0
```

### Late snapshot · exit 0

```sh
python3 -B src/reference.py fixtures/late.csv snapshot
```

```text
t=6 read=B/CC/6 | t=7 load=B/CC/6 | t=9 read=B/CC/6 | t=10 load=B/CC/6
PASS both ticks agree
```

### Missed snapshot · exit 1

```sh
python3 -B src/reference.py fixtures/missed.csv snapshot
```

```text
t=6 read=B/CC/6 | t=7 load=A/REST/0 | t=9 read=B/CC/6 | t=10 load=B/CC/6
FAIL t=7 load saw A/REST/0
```

### Gap rewrite · exit 1

```sh
python3 -B src/reference.py fixtures/gap.csv rewrite
```

```text
FAIL unknown: expected adopt before read
```

## Unit tests

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 12 tests and `OK`. A deliberate replay failure is a successful test when the expected reason matches.
