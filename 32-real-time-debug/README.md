# 32 · What Did the Debugger Really Show?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md) · [Model](src/check.py) · [Tests](tests/test_check.py)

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
