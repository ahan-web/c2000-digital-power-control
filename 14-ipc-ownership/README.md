# Release a single slot after a matching acknowledgment

Digital Power Control on the TMS320F28377D · Part 14

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## Run locally

Use Python 3.8 or later with the standard library. Run each command separately from this directory. All inputs are synthetic. No hardware is involved.

Rows give an integer tick, action and session.request tag. File order settles ties. An offer to a busy slot stays with its caller until a new offer. Copy marks the last original read. ACK releases only that copied tag. Reset cancels work and starts a new epoch. Request tags are unique within an epoch. The checker tracks deferred callers for completeness without storing payloads.

Ages through 3 ticks are allowed. A second unsuccessful poll ends the run even within one tick. These invented budgets are independent. Time advances only on rows. Expiry is checked before processing a row. There is no interrupt simulation, autonomous retry, measured latency or hardware reset procedure.

## Replays

### Burst · exit 0

```sh
python3 -B src/slot.py fixtures/burst.csv
```

```text
publish 1.A | busy 1.B | copy 1.A | release 1.A | publish 1.B | copy 1.B | release 1.B
PASS idle
```

### Late · exit 1

```sh
python3 -B src/slot.py fixtures/late.csv
```

```text
publish 1.A | copy 1.A
FAIL late ACK 1.A age=4
```

### Spin · exit 1

```sh
python3 -B src/slot.py fixtures/spin.csv
```

```text
publish 1.A | busy 1.B
FAIL poll budget exhausted slot=1.A
```

### Reset · exit 1

```sh
python3 -B src/slot.py fixtures/reset.csv
```

```text
publish 1.B | copy 1.B | epoch=2 | publish 2.B | copy 2.B
FAIL stale ACK 1.B slot=2.B
```

## Unit tests

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 11 tests and `OK`. A deliberate replay failure is a successful test when the expected reason matches.
