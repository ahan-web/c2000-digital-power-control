# 05 · Check a two-channel schedule

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

Use Python 3.8+ and its standard library in this directory. All timestamps are invented. No target or data capture is involved.

```sh
python3 -B -m unittest discover -s tests -v
python3 -B src/ticks.py fixtures/regular.csv
python3 -B src/ticks.py fixtures/missed.csv
```

The tests and regular case exit 0. The final command intentionally exits 1. Expected lines for the regular case follow.

```text
X n=6 mean=24.0 max=24 us
Y n=6 mean=24.0 max=24 us
PASS
```

With a missing update the first line becomes `X n=5 mean=30.0 max=48 us`. Y is unchanged. The diagnostic is `missing slot=4 channel=X` followed by `X 24->72 gap=48 expected=24 us` and `FAIL`.

## Input contract

Each CSV row identifies a scheduled slot, the channel that reached the update point and its virtual timestamp in integer microseconds. Slots 0 through 11 alternate X and Y every 12 µs from zero. Missing work does not renumber later slots. The audit checks order, assignment, coverage, timestamp and every consecutive gap. The mean excludes unobserved intervals outside the trace.

Change only 48 to 54 in a copy of the regular CSV. X still averages 24 µs, but the maximum becomes 30 µs and both adjacent intervals fail. A missing endpoint is visible through slot coverage even without a bounding gap.

This deliberately exact clock ignores jitter tolerances, execution duration, event coalescing, ADC age and PWM phase. A missing row alone cannot distinguish a dropped record from missed work.
