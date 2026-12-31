# 12 · How Many Current Loops Are Running?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## Interpret a snapshot

Demand means signed amperes for CC and PULSE, signed watts for CP and positive ohms for CR. Positive current charges the battery through its positive terminal. Use a positive representative voltage and positive channel capacities. CR models a discharging load. CP and CR reject denominators below 0.1 in their respective units. Only PULSE uses the integer tick and half-open start and end in the calculation. All rows supply integer timing fields. The observations are ideal simultaneous amperes, independent of the allocation.

For sums and limits the arithmetic tolerance is 1e-9 A. The CLI rejects either a request or a sample beyond a limit, a wrong total or nonzero pulse samples at zero demand. A passing sum with both branches inside limits need not match each reference. Equal and weighted policies assume no prior load. The pulse row models one queue entry. Zero pulse demand requires exactly zero samples. In CC, opposing currents can cancel at a zero total. This is no test for circulation. Real decay, acquisition skew, sensor offsets, conversion cadence and protection are outside the experiment.

## Run locally

Use Python 3.9+ with the standard library from this directory. [Inputs](fixtures/sharing.csv) are synthetic. No board or network is involved. Run each command separately.

```sh
python3 -B -m unittest discover -s tests -v
```

Expect `OK`. The [model](src/model.py) prints the following results. [Tests](tests/test_model.py) also exercise boundary cases.

## Passing cases (exit 0)

```sh
python3 -B src/model.py fixtures/sharing.csv equal
```

```text
total=4 refs=2,2 observed_sum=4 A
PASS sums and channel limits
```

```sh
python3 -B src/model.py fixtures/sharing.csv weighted
```

```text
total=4 refs=1.5,2.5 observed_sum=4 A
PASS sums and channel limits
```

```sh
python3 -B src/model.py fixtures/sharing.csv power
```

```text
total=4 refs=2,2 observed_sum=4 A
PASS sums and channel limits
```

```sh
python3 -B src/model.py fixtures/sharing.csv resistor
```

```text
total=-4 refs=-2,-2 observed_sum=-4 A
PASS sums and channel limits
```

```sh
python3 -B src/model.py fixtures/sharing.csv pulse
```

```text
total=4 refs=2,2 observed_sum=4 A
PASS sums and channel limits
```

```sh
python3 -B src/model.py fixtures/sharing.csv idle
```

```text
total=0 refs=0,0 observed_sum=0 A
PASS sums and channel limits
```

## Intentional failures (exit 1)

```sh
python3 -B src/model.py fixtures/sharing.csv over
```

```text
total=4 refs=2,2 observed_sum=4 A
FAIL sample channel 1 over 3 A
```

```sh
python3 -B src/model.py fixtures/sharing.csv infeasible
```

```text
total=4 refs=2,2 observed_sum=4 A
FAIL request channel 1 over 1.5 A
```

```sh
python3 -B src/model.py fixtures/sharing.csv lowV
```

```text
FAIL voltage below 0.1 V
```

```sh
python3 -B src/model.py fixtures/sharing.csv lowR
```

```text
FAIL resistance below 0.1 ohm
```

```sh
python3 -B src/model.py fixtures/sharing.csv expired
```

```text
total=0 refs=0,0 observed_sum=4 A
FAIL nonzero sample outside commanded pulse or at zero demand
```

```sh
python3 -B src/model.py fixtures/sharing.csv short
```

```text
total=4 refs=2,2 observed_sum=3.5 A
FAIL sample sum mismatch
```
