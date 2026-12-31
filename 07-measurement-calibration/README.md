# 07 · Verify a signed current conversion

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host exercise

[Source](src/calibrate.c) · [Types](src/calibrate.h) · [Tests](tests/test_calibrate.c)

Fit two averaged anchors. The printed zero belongs to the line. With residuals the sign changes between codes 1784 and 1785. Expect −1.460 and +1.540 A with residuals. With `--fault` the line alone gives `FAIL 1500 exceeds 0.03 A tolerance`. Try `--unit`, `--reversed` and `--coincident` for the other invalid records (each exits 1).

C and Python agree across five tables on fit status and the four held-out comparisons across the two valid fits. C uses two 16-bit counts per anchor, signed milliamperes and up to four knots in amperes. It round-trips floating fields through hexadecimal text and copies the knot count. Python exercises JSON. In the linear case, C prints the failure on stdout after code 1500 and continues with code 2100. Python reports the failure on stderr after checking both codes. C also rejects adjacent knots with equal rounded outputs. Neither checks C28x storage layout, floating-point ABI or physical persistence.

Run here with the built-in synthetic records, without Python or an SDK. Use a host with exact-width 16-bit and 32-bit integers and binary64 doubles. Compare the results with the [fixtures](fixtures/) and Python runs below. The default and tests exit 0. The last command intentionally exits 1.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-07.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## Python reference

Run from this directory with Python 3.8+ and its standard library. Each command reads a synthetic JSON table. The save and restore operation is an in-memory JSON round trip.

```sh
python3 -B -m unittest discover -s tests -v
python3 -B src/calibrate.py fixtures/current.json
python3 -B src/calibrate.py fixtures/linear.json
python3 -B src/calibrate.py fixtures/unit.json
python3 -B src/calibrate.py fixtures/reversed.json
python3 -B src/calibrate.py fixtures/coincident.json
```

The tests and first table return 0. Expected good output follows.

```text
slope=0.005000 A/count zero=1800.00 counts
1500 ref=-1.450 before=-1.460 after=-1.460 error=-0.010 A
2100 ref=1.530 before=1.540 after=1.540 error=+0.010 A
PASS
```

Each remaining table returns 1. Expect `FAIL 1500 exceeds 0.03 A tolerance`, `FAIL expected A`, `FAIL unordered knots` and `FAIL invalid anchor span`, respectively.

## Reading the tables

Each anchor is a list of counts paired with a reference in amperes. The means must increase by at least 100 counts and current must increase. Positive current enters the positive battery terminal. The optional residual table pairs counts with additive amperes, interpolated linearly. End corrections must be zero and the corrected map must increase strictly. No extrapolation is allowed.

Checks use separate count and reference pairs. Expect identical before and after results, and absolute error at most 0.03 A with 1e-12 A arithmetic slack. The caller supplies finite numeric values and independent references in the stated schema. The exercise cannot establish their provenance, the truth of a unit label, storage integrity, analog accuracy or drift.
