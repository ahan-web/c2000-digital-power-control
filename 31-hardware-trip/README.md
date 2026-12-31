# 31 · Can a Trip Reach the PWM Without an ISR?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md) · [Model](src/check.py) · [Tests](tests/test_check.py)

## Scope and input

Each row is a separate idealized route. A high pulse occupies [start,end). The counter boundary follows the pulse. A later review marker models an authorized OST clear. The route fields wired, active_high and force_low use 0 or 1. The ISR is only a time marker. The route must be connected, interpret high as active and force a normally high logical output low before ISR entry. Intervals in the output include both endpoints. The flag is the aggregate CBC or OST indication.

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
CBC low=2..7 flag=2..11 ISR=7
OST low=2..10 flag=2..10 ISR=7
PASS
```

### Flag only · exit 1

```sh
python3 -B src/check.py fixtures/flag_only.csv
```

```text
CBC low=2..7 flag=2..11 ISR=7
OST low=none flag=2..10 ISR=7
FAIL OST flag without output action
```

### Inverted · exit 1

```sh
python3 -B src/check.py fixtures/inverted.csv
```

```text
CBC low=0..11 flag=0..11 ISR=7
OST low=2..10 flag=2..10 ISR=7
FAIL CBC wrong polarity or onset
```

### Open · exit 1

```sh
python3 -B src/check.py fixtures/open.csv
```

```text
CBC low=none flag=none ISR=7
OST low=2..10 flag=2..10 ISR=7
FAIL CBC no routed event
```

## Interpretation

The negative cases break continuity, invert the sense or omit the output action. The CBC flag remains through the last slot. The OST clear also clears its aggregate indication in this model. Pulse qualification, persistent physical faults across a boundary, physical propagation, separate source flags and restart authorization are outside the exercise. Low is an example logic level with no assigned physical safety meaning.
