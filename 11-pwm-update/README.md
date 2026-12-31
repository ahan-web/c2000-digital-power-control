# 11 · Which PWM Cycle Gets the New Duty?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host lab

[Source](src/shadow.c) · [Types](src/shadow.h) · [Tests](tests/test_shadow.c)

Compare the next zero for two aligned up counters. Time is scaled by SYSCLK in MHz so a fractional period cannot turn a near miss into a tie.

Run from this directory. The C example embeds synthetic inputs and needs no Python or SDK.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-11.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

Expect compares `545,320`, both loads at 20000 ns and `PASS same zero`. Moving B by 500 ns puts its load at 40000 ns and gives `FAIL different load cycles`. The example and tests exit 0 on success. The final command intentionally exits 1.

All five typed cases matched Python exactly on status and, when defined, period, compares and loads. Use integer MHz, decoded integer divisors, mV and nonnegative integer ns. This host calculation has no C28x peripheral access, setup window or absolute deadline.

## Predict activation

Each case gives SYSCLK in MHz, three decoded division factors, TBPRD, bus and requested differential voltage in volts and write completion times in ns from a common zero. The first divider is the module divider. HSPCLKDIV and CLKDIV follow it. Use the supplied legal local divisors and period range. The model checks the module clock rule in [SPRS880P §6.9.3.2.2.1](https://www.ti.com/lit/ds/symlink/tms320f28377d.pdf#page=65), with no PLL or device-wide validation.

The A duty is 0.4 plus command divided by bus, clipped to 0.10 through 0.70. B stays at 0.4. The paired and split rows differ only in B timing. Positive bus voltage is a mathematical precondition, insufficient to establish sensor validity. Exact ties are unresolved. Previous active compares, dead time, trip logic, gate polarity, shadow overwrite and pin behavior are out of scope.

## Run locally

Use Python 3.9+ with the standard library from this directory. [Inputs](fixtures/events.csv) are synthetic. No board or network is involved. Run each command separately.

```sh
python3 -B -m unittest discover -s tests -v
```

Expect `OK`. The [model](src/model.py) prints the following results. [Tests](tests/test_model.py) also exercise boundary cases.

## Passing cases (exit 0)

```sh
python3 -B src/model.py fixtures/events.csv paired
```

```text
period_ns=20000 compare=545,320 loads_ns=20000,20000
PASS same zero
```

## Intentional failures (exit 1)

```sh
python3 -B src/model.py fixtures/events.csv split
```

```text
period_ns=20000 compare=545,320 loads_ns=20000,40000
FAIL different load cycles
```

```sh
python3 -B src/model.py fixtures/events.csv clock
```

```text
FAIL EPWMCLK=160 MHz violates module clock rule
```

```sh
python3 -B src/model.py fixtures/events.csv link
```

```text
FAIL invalid link voltage
```

```sh
python3 -B src/model.py fixtures/events.csv tie
```

```text
FAIL write on zero, ordering unresolved
```
