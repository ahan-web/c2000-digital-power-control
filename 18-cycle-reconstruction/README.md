# 18 · Can You Reconstruct One Control Cycle?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

## C11 host lab

[Implementation](src/cycle.c) · [Record types](src/cycle.h) · [Tests](tests/test_cycle.c)

Index the eleven observations by event, check completeness, then keep every reason tied at the earliest failing tick. The normal cycle gives `age=1 slack=2 active=13 feedback=1A` (exit 0). With `--fault`, the write slips past the intended load. Expect `first=10 reason=load-generation,deadline,active-compare age=1 slack=-1` (exit 1).

Typed records cover all six Python examples. Use one character per channel and generation, a missing-field marker for unknown data, and signed 32-bit ticks and values. Differences use 64 bits. The host clock is synthetic and has no wrap or link to a C28x PWM time base.

Run from this directory. The tests exit 0 silently on success.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-18.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## One recorded cycle

Use exactly one row per event. File order is irrelevant. Ticks share an integer clock. The host row defines the expected channel and command generation. The sample and fault rows use a dash as a generation placeholder. All other generation tags must match the host. Host, receive, adopt, sample, reference and report values are signed integer amperes, positive for charging into the positive battery terminal. The fault field must be zero for this running cycle.

Require host < receive < adopt < reference < effort < write. Sample age at reference use must be 0 through 2 ticks. Fault and reference share a tick, as do effort and limit. Effort must precede load. Report follows both load and write. The dash must occur only in the two generation fields described above. A missing event, duplicate, invalid generation placeholder, `?` field or inconsistent clock yields UNKNOWN. Supply integer ticks and values otherwise. This checker assumes a well-formed CSV.

The reference must equal the requested current. Effort is twice the difference between reference and sample in invented counts. Clip to ±3 and add 10 for the written compare count. Both write and load must equal the biased limit. The intended load must be strictly later than the write and carry the expected generation. Report the sample unchanged. All comparisons are exact. Slack equals load tick minus write tick. A missed deadline is marked at the intended load. A stale sample is marked when consumed.

FAIL lists all discrepancies at the earliest failing tick. UNKNOWN also exits 1 because the cycle cannot be certified. The old, stale and late inputs isolate three different failures. Combined retains the earliest failure. Missing removes a write timestamp. This is an offline check of declared evidence, with no simulated converter, peripheral, oscillator, physical trip or clock synchronization.

## Reproduce

Run from this directory with Python 3.8+ and its standard library. All data are synthetic. No devices or network access are involved.

```sh
python3 -B -m unittest discover -s tests -v
```

### normal.csv (exit 0)

```sh
python3 -B src/cycle.py fixtures/normal.csv
```

```text
PASS channel=L generation=B age=1 slack=2 active=13 feedback=1A
```

### old.csv (exit 1)

```sh
python3 -B src/cycle.py fixtures/old.csv
```

```text
FAIL first=4 reason=adopt-generation,adopt-target age=1 slack=2
```

### stale.csv (exit 1)

```sh
python3 -B src/cycle.py fixtures/stale.csv
```

```text
FAIL first=6 reason=stale-sample age=5 slack=2
```

### late.csv (exit 1)

```sh
python3 -B src/cycle.py fixtures/late.csv
```

```text
FAIL first=10 reason=load-generation,deadline,active-compare age=1 slack=-1
```

### combined.csv (exit 1)

```sh
python3 -B src/cycle.py fixtures/combined.csv
```

```text
FAIL first=4 reason=adopt-generation,adopt-target age=5 slack=-1
```

### missing.csv (exit 1)

```sh
python3 -B src/cycle.py fixtures/missing.csv
```

```text
UNKNOWN missing=write.tick
```
