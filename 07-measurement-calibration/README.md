# 07 · Verify a signed current conversion

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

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
