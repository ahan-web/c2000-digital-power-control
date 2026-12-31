# 17 · What Actually Stopped the Output?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

## C11 host lab

[Implementation](src/response.c) · [Record types](src/response.h) · [Tests](tests/test_response.c)

Replay the observations against a separate state machine. A beat refreshes the clock before expiry. A healthy reset releases the latch to idle and preserves the episode history. The default prints `PASS ticks=14 first=current@5,silence@13 end=locked` (exit 0). With `--fault`, the observed permit stays high and the audit reports `tick=5 permit expected=0 observed=1` (exit 1).

The C tests use typed observations for all four Python traces. This host model keeps at most 32 virtual ticks per call. Its counters have no conversion to C28x interrupt latency, and a software permit gives no evidence of a hardware trip.

Run from this directory. The tests exit 0 silently on success.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-17.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## How to read the observations

Each row is one consecutive virtual tick starting at zero. The first four fields are inputs. The last three give the observed phase, retained cause and binary software permission after that tick. A dash means no request or no latched cause. A missing heartbeat at startup or an age of at least three ticks means silence. A beat on the deadline refreshes the clock before the check. An asserted overcurrent flag (`oc`) outranks simultaneous silence. Neither has physical units.

Begin idle. Start from idle, pause from run and resume from paused. Finish returns an unlocked machine to idle. A fault overrides all requests and locks the machine. Keep its first cause until a healthy reset returns it to idle. Ignore other requests while locked. Requests that do not apply to the current phase are ignored. Reset has no effect outside the locked phase. Only run permits output. For each row compare cause, phase and permission exactly, in that order, and stop at the first mismatch. Thus the premature restart first appears as a missing cause.

The positive trace ends locked by design. The three negative cases leave permission asserted, replace the initiating cause or accept an early restart. Inputs assume complete ticks and a single clock. Passing says nothing about interrupt latency, gate signals, current extinction or safe recovery on hardware.

## Reproduce

Run from this directory with Python 3.8+ and its standard library. All data are synthetic. No devices or network access are involved.

```sh
python3 -B -m unittest discover -s tests -v
```

### sequence.csv (exit 0)

```sh
python3 -B src/response.py fixtures/sequence.csv
```

```text
PASS ticks=14 first=current@5,silence@13 end=locked
```

### permit.csv (exit 1)

```sh
python3 -B src/response.py fixtures/permit.csv
```

```text
FAIL tick=5 permit expected=0 observed=1 first=current@5
```

### overwrite.csv (exit 1)

```sh
python3 -B src/response.py fixtures/overwrite.csv
```

```text
FAIL tick=7 cause expected=current observed=silence first=current@5
```

### restart.csv (exit 1)

```sh
python3 -B src/response.py fixtures/restart.csv
```

```text
FAIL tick=8 cause expected=current observed=- first=current@5
```
