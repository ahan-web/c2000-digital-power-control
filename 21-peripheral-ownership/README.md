# 21 · Assign startup and service separately

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host lab

[Implementation](src/ownership.c) · [Record types](src/ownership.h) · [Tests](tests/test_ownership.c)

Replay the startup events in order. Each resource retains its own accepted milestones. A successful poll can precede a working interrupt, and later success cannot erase a race. The default gives `PASS sample=CPU2 net=CM` (exit 0). With `--fault`, steps 7, 13 and 17 report duplicate initialization, early access and an empty vector (exit 1).

The typed ready and race traces cover both Python CSV examples. These host events describe one fictional startup. They do not configure a C28x or CM, test interrupt routing or model resets.

Run from this directory. The tests exit 0 silently on success.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-21.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

Read each CSV in file order. Each row is a reported event for one fictional resource. CPU1 coordinates `pins` and `clock`. CPU2 serves `sample` and CM serves `net`. The service core reports `boot` (online), `buffer` (usable memory), `vector` (handler installed), `init`, `access` (polling) and `irq` (interrupt delivery).

`boot` is a per-resource readiness observation. Both buffer and vector require it. Initialization also requires pins, clock and buffer. Polling requires initialization. An interrupt additionally requires a vector. The trace must demonstrate successful polling and interrupt delivery on both resources.

## Reproduce

Run each command separately from this directory using Python 3.9+ and its standard library. All input is synthetic.

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 8 passing tests and exit 0.

### Accept ready.csv (exit 0)

```sh
python3 -B src/ownership.py fixtures/ready.csv
```

```text
PASS sample=CPU2 net=CM
```

### Reject race.csv (exit 1)

```sh
python3 -B src/ownership.py fixtures/race.csv
```

```text
7 sample CPU1 duplicate init
13 net CM before init
17 net CM empty vector
```

## Interpretation and limits

The duplicate is classified before checking the actor. A rejected event grants no permission and its error survives later valid events. Compare the extra rows in the race trace with the accepted trace. Removing only the early poll still leaves two defects.

Supply known resource and event names. This single startup model trusts the reported milestones, assumes a continuously online coordinator, and omits resets, simultaneous operations, register permissions, real pin multiplexing and interrupt masking.

[TI SPRACQ1 §3.1.10](https://www.ti.com/lit/pdf/spracq1) · [TI SPRU514W §6.3](https://www.ti.com/lit/ug/spru514w/spru514w.pdf)
