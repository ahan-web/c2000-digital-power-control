# 30 · Did the Math Accelerator Meet the Deadline?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md) · [Model](src/check.py) · [Tests](tests/test_check.py)

## Scope and input

Compare the recorded values before limiting. Each fictitious tick number pairs the same input across two paths. Decimal strings are the recorded results, not inputs to a floating-point emulator. The upper limit engages at 0.8 inclusive. Absolute error may reach 0.000001, but the decisions must match. Elapsed times in arbitrary units start at sample availability and end at the compare write. Both paths must finish strictly before the row budget. Slack is budget minus elapsed time.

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
means=8.00/5.00 trial_min_slack=4 max_error=0.0000002
PASS
```

### Late · exit 1

```sh
python3 -B src/check.py fixtures/late.csv
```

```text
means=8.00/6.25 trial_min_slack=-1 max_error=0.0000002
FAIL tick 2 trial_ticks=11 outside [0,10)
```

### Rounding · exit 1

```sh
python3 -B src/check.py fixtures/rounding.csv
```

```text
means=8.00/5.00 trial_min_slack=4 max_error=0.0000002
FAIL tick 2 limiter branch changed
```

## Interpretation

The late case changes only elapsed time. The rounding case changes only the candidate value. A smaller mean cannot rescue either failure. Decimal arithmetic makes the boundary reproducible. It says nothing about the target instruction sequence, floating-point exceptions or worst-case timing.
