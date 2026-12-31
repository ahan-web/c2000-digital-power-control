# 32 · What Did the Debugger Really Show?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md) · [Model](src/check.py) · [Tests](tests/test_check.py)

## C11 host exercise

[Source](src/capture.c) · [Record types](src/capture.h) · [C tests](tests/test_capture.c)

One bit per slot tracks what the display saw, what it missed and where peripheral counters changed during a foreground pause. The fixture assumes progress counters without resets. Claims apply to the whole window. A pair needs exactly one read of each field at the same slot, even if the foreground counter repeats.

Run from this directory with a C11 compiler. The examples use the synthetic records directly and need no Python or device SDK.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-32.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault  # expected exit 1
)
```

Expect `unseen=[2] split=4,5 reads=[3]/[3]` and `PASS`. The fault moves the second read to slot 4 and rejects the pair. The tests shift display phase to catch the same pulse without changing the event. The normal run and the C tests both exit 0.

The slot sets and decisions matched Python on normal, frozen, mixed and quiet. C accepts 1–32 typed records with numeric counters and combines failed claims in a bit mask. Python reads the CSV fields directly. Atomic records are assumed here. A C28x debugger read or a 32-bit mask alone cannot guarantee a coherent capture.

## Scope and input

Each slot is an invented atomic record. The foreground, timer, serial and PWM columns are progress counters. A repeated foreground number represents a pause by construction. Event, display and read flags must be 0 or 1. A display bit selects an instantaneous sample of the event level. The two read bits mark the records chosen for a proposed pair. Claims apply to the whole window. observe makes no assertion, pair needs one shared slot, quiet asserts no recorded events and frozen asserts peripheral stillness during a foreground pause.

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
display=[0, 4, 8] unseen=[2] split=4,5 reads=[3]/[3]
PASS
```

### Frozen · exit 1

```sh
python3 -B src/check.py fixtures/frozen.csv
```

```text
display=[0, 4, 8] unseen=[2] split=4,5 reads=[3]/[3]
FAIL peripheral advanced during foreground pause
```

### Mixed · exit 1

```sh
python3 -B src/check.py fixtures/mixed.csv
```

```text
display=[0, 4, 8] unseen=[2] split=4,5 reads=[3]/[4]
FAIL pair lacks a common capture slot
```

### Quiet · exit 1

```sh
python3 -B src/check.py fixtures/quiet.csv
```

```text
display=[0, 4, 8] unseen=[2] split=4,5 reads=[3]/[3]
FAIL quiet claim contradicted by time record
```

## Interpretation

The normal claim concerns the pair only. An unseen pulse is expected. The three counterexamples assert silence, join different slots or claim a global freeze. No CCS access is performed. Slot equality only works because the fixture defines an atomic record. Sampling and reads on a device need their own coherence and side-effect analysis.
