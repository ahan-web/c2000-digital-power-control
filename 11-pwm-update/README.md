# 11 · Which PWM Cycle Gets the New Duty?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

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
