# 10 · Who Owns the Current Reference in CV Mode?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host lab

[Source](src/takeover.c) · [Types](src/takeover.h) · [Tests](tests/test_takeover.c)

A fresh step gets a 50 mV entry band. Once CV takes over, preload its state and skip integration on that sample. Integer millivolts and microamps keep half-milliamp updates exact.

Run from this directory. The C example embeds synthetic inputs and needs no Python or SDK.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-10.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

Expect `PASS ownership and reference`. With a cold start at k=2, CV selects −2 A and reports `FAIL k=2 expected CV 2.000 A`. The example and tests exit 0 on success. The final command intentionally exits 1.

Owner, event and signed reference matched Python exactly for all 12 typed rows in normal, reverse, stale and cold runs. Inputs use signed 16-bit mV and mA, with a checked 32-bit state in µA. The host replay assumes consistent steps and models no C28x interrupt timing or battery dynamics.

## Read the transfer trace

A new step number starts a fresh decision. The input supplies direction, voltage target and sample in volts, signed CC demand in amperes and independently expected owner and selected reference. Positive means charging into the positive terminal. The fixture assumes consistent signs and a fixed direction, target and CC demand within a step. The model does not validate those assumptions. Decimal arithmetic preserves equality at the entry band.

A reversed comparison changes the initial owner. A stale latch changes the next step. A cold integral state breaks continuity even though the owner is correct. The failure excerpts show the final sample and reason. The CLI compares owner and current. Tests count events separately. There is no plant, asynchronous notification, voltage protection or guarantee against reversal.

## Run locally

Use Python 3.9+ with the standard library from this directory. [Inputs](fixtures/steps.csv) are synthetic. No board or network is involved. Run each command separately.

```sh
python3 -B -m unittest discover -s tests -v
```

Expect `OK`. The [model](src/model.py) prints the following results. [Tests](tests/test_model.py) also exercise boundary cases.

## Passing cases (exit 0)

```sh
python3 -B src/model.py fixtures/steps.csv
```

```text
k=0 step=1 event=0 CC 2.000 A
k=1 step=1 event=0 CC 2.000 A
k=2 step=1 event=1 CV 2.000 A
k=3 step=1 event=0 CV 1.940 A
k=4 step=1 event=0 CV 1.995 A
k=5 step=1 event=0 CV 2.000 A
k=6 step=2 event=0 CC -2.000 A
k=7 step=2 event=0 CC -2.000 A
k=8 step=2 event=1 CV -2.000 A
k=9 step=2 event=0 CV -1.940 A
k=10 step=2 event=0 CV -1.995 A
k=11 step=3 event=1 CV 2.000 A
PASS ownership and reference
```

## Intentional failures (exit 1)

```sh
python3 -B src/model.py fixtures/steps.csv --fault reverse
```

```text
k=0 step=1 event=1 CV 2.000 A
FAIL k=0 owner=CV expected=CC
```

```sh
python3 -B src/model.py fixtures/steps.csv --fault stale
```

```text
k=6 step=2 event=0 CV 2.000 A
FAIL k=6 owner=CV expected=CC
```

```sh
python3 -B src/model.py fixtures/steps.csv --fault cold
```

```text
k=2 step=1 event=1 CV -2.000 A
FAIL k=2 first CV reference expected=2.000 A
```
