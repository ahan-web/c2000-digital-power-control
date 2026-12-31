# 05 · Check a two-channel schedule

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host exercise

[Source](src/ticks.c) · [Types](src/ticks.h) · [Tests](tests/test_ticks.c)

Keep the original slot number when a visit disappears. Both channels normally show six visits and 24 µs gaps. With `--fault`, expect `missing slot=4 channel=X` and a 48 µs gap. The tests also delay one visit while the mean stays at 24 µs.

C and Python agree across both traces on counts, means, maxima, missing slots and abnormal gaps. C summarizes invalid rows and timestamp offsets as counts. The fixed 12-slot schedule uses signed microseconds and widened differences. C28x timer rollover, interrupt latency and recorder loss are outside the model.

Run here with the built-in synthetic records, without Python or an SDK. Use a host with 32-bit and 64-bit exact-width integers. Compare the results with the [fixtures](fixtures/) and Python runs below. The default and tests exit 0. The last command intentionally exits 1.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-05.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## Python reference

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
