# 33 · Why Can Current Still Flow With PWM Off?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md) · [Model](src/check.py) · [Tests](tests/test_check.py)

## C11 host exercise

[Source](src/paths.c) · [Record types](src/paths.h) · [C tests](tests/test_paths.c)

Represent each device by the directions it passes, then intersect those sets for a series pair. Comparing the resulting bits with the demand identifies each unexpected path. Missing device evidence stays unknown.

Run from this directory with a C11 compiler. The examples use the synthetic records directly and need no Python or device SDK.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-33.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault  # expected exit 1
)
```

Expect `PASS` with both healthy off pairs blocking LR and RL. The fault shorts Q1 in the common-source pair and reports `FAIL source LR conducts`. Move the short to Q2 in the tests and RL becomes possible instead. The normal run and the C tests both exit 0.

Typed cases matched Python on normal, pwm_only and short, including unknown evidence and the individual direction results. The tests distinguish an unknown result (`paths < 0`) from two blocked paths. This host model reads no C28x PWM or gate registers and cannot establish current magnitude or isolation.

## Scope and input

Read LR as a possible path from L to R and RL as the reverse. A 1 means available under sufficient bias. In the single layout the source is L. In source and drain layouts Q1 is on the left and the named terminal is shared. An on or short element passes either direction. An off element passes only source to drain. The require column states the test expectation. forward allows LR only, both requires both directions, neither requires blocking in both.

## Reproduce

Use Python 3.9 or later with the standard library from this directory. All commands run offline against the supplied CSV schema. No target, probe or power source is involved.

```sh
python3 -B -m unittest discover -s tests -v
```

The test suite should end in `OK`. Run the examples individually. Exit 1 is expected for a rejected case.

### Normal · exit 0

```sh
python3 -B src/check.py fixtures/normal.csv
```

```text
single off LR=1 RL=0
source on/on LR=1 RL=1
source off/off LR=0 RL=0
drain on/on LR=1 RL=1
drain off/off LR=0 RL=0
PASS
```

### PWM only · exit 1

```sh
python3 -B src/check.py fixtures/pwm_only.csv
```

```text
FAIL source path unknown from device evidence
```

### Short · exit 1

```sh
python3 -B src/check.py fixtures/short.csv
```

```text
single off LR=1 RL=0
source on/on LR=1 RL=1
source short/off LR=1 RL=0
drain on/on LR=1 RL=1
drain off/off LR=0 RL=0
FAIL source LR conducts
```

## Interpretation

A short in Q1 bypasses one barrier. The PWM-only case lacks individual state evidence and cannot support a verdict. The model excludes breakdown, leakage, parasitics, bypasses, driver behavior and stored energy. It never computes current or certifies disconnection.
