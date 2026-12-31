# 34 · What Can a Damaged Power Stage Tell Us?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md) · [Model](src/check.py) · [Tests](tests/test_check.py)

## Scope and input

Group records by case in file order. Each case must start at slot 0, advance by one, contain synchronized in-range records and end with a single terminal marker. Screen samples are insufficient. All quantities are invented integers. The final field uses a dash until the terminal row, which requires a nonempty marker. Positive current enters the positive battery terminal. The markers are absolute current at least 6 and voltage at least 8 in arbitrary units. Coincident violations share a slot. Command and applied are version tags. Trip, gate and halt provide context only.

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
A final=STOP first=I@2
B final=STOP first=V@1
PASS
```

### Clipped · exit 1

```sh
python3 -B src/check.py fixtures/clipped.csv
```

```text
A final=STOP first=unknown
B final=STOP first=V@1
FAIL A sensor out of range
```

### Clock · exit 1

```sh
python3 -B src/check.py fixtures/clock.csv
```

```text
A final=STOP first=I@2
B final=STOP first=unknown
FAIL B clock alignment unknown
```

### Gap · exit 1

```sh
python3 -B src/check.py fixtures/gap.csv
```

```text
A final=STOP first=unknown
B final=STOP first=V@1
FAIL A gap or reorder
```

### Screen · exit 1

```sh
python3 -B src/check.py fixtures/screen.csv
```

```text
A final=STOP first=unknown
B final=STOP first=unknown
FAIL A display-only evidence
FAIL B display-only evidence
```

## Interpretation

A failing window gets unknown even if a plausible event is visible. Gap, range failure, clock uncertainty and display sampling are independent rejection reasons. A pass means the window can be classified under these conventions. It cannot rank physical causes, establish survival or exclude unsampled events.
