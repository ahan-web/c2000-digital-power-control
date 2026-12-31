# 34 · What Can a Damaged Power Stage Tell Us?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md) · [Model](src/check.py) · [Tests](tests/test_check.py)

## C11 host exercise

[Source](src/window.c) · [Record types](src/window.h) · [C tests](tests/test_window.c)

Validate the entire window before returning a first sampled violation. The signed current check covers both polarities without negating the most negative integer. Simultaneous markers survive as a tie. Even a bad tail invalidates a plausible earlier hit.

Run from this directory with a C11 compiler. The examples use the synthetic records directly and need no Python or device SDK.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-34.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault  # expected exit 1
)
```

Expect `I@2` for A, `V@1` for B and `PASS`. The fault clears A’s range flag at slot 2. A becomes unknown with `sensor out of range`, while B still reports `V@1`. The normal run and the C tests both exit 0.

Findings and rejection reasons matched Python for normal, clipped, clock, gap and screen. Python groups the CSV by case. C takes one pre-grouped window per call, with 32-bit quantities, an explicit numeric decode error flag and ASCII terminal markers. As in Python, “display-only evidence” flags any display row, even in a mixed window. This host analysis assumes captured data and implements no C28x logging or protection. It cannot identify a physical cause.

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
