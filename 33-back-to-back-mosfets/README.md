# 33 · Why Can Current Still Flow With PWM Off?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md) · [Model](src/check.py) · [Tests](tests/test_check.py)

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
