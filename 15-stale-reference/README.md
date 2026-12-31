# Publish one coherent reference at adoption

Digital Power Control on the TMS320F28377D · Part 15

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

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
