# 16 · Can Telemetry Prove Current Tracking?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

## C11 host lab

[Implementation](src/telemetry.c) · [Record types](src/telemetry.h) · [Tests](tests/test_telemetry.c)

The C audit integrates signed current and power before smoothing. It tracks display error in units of 2⁻⁴⁰ A, enough for 20 successive divisions by four. Changing the observed target resets that error. The default square wave gives `4C,32J` and exits 0. With `--fault`, alternating errors preserve both totals but give `peak_A=1/0.250` and `FAIL hidden-error` (exit 1).

The typed examples cover all three Python CSV cases, including the dropped report. Python accepts longer traces and uses fractions. C limits each trace to 20 intervals with signed 32-bit endpoints in seconds and signed 16-bit A and V. Host arithmetic costs and struct layout say nothing about execution on a C28x with 16-bit C bytes.

Run from this directory. The tests exit 0 silently on success.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-16.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## What the table means

All fields are integers. Intervals must be contiguous with positive duration. Each row describes a left-closed, right-open interval in seconds on one channel. Integer amperes are positive into the positive battery terminal. Voltage is in volts. The voltage and feedback remain constant over each interval. The first report must arrive. A zero in `sent` drops only the report. The full table supplies the end time and the hidden reference, neither of which a receiver can infer from a missing message alone.

The first number in `peak_A` is the largest absolute feedback error over all intervals. The second is the largest display error at delivered updates only, rounded to three decimals. Seed the display with the target at the first delivery and each observed target change, then use (3 × previous display + feedback) / 4. Exact rational comparisons use a synthetic tolerance of 0.30 A. Exceeding it in feedback yields `hidden-error` if the display stays within tolerance, otherwise `tracking-error`.

Compare signed charge and energy in C and J using exact integer arithmetic. `full` integrates every interval. `hold` extends the latest delivered feedback and power through gaps. `fixed` gives each delivery one second. Any mismatch with full charge or energy yields the corresponding bias flag. Loss is counted independently. PASS can coexist with missing reports if the checked errors and totals satisfy the criteria. This audit cannot establish actual current, infer missing edges or calibrate a sensor.

## Reproduce

Run from this directory with Python 3.8+ and its standard library. All data are synthetic. No devices or network access are involved.

```sh
python3 -B -m unittest discover -s tests -v
```

### square.csv (exit 0)

```sh
python3 -B src/telemetry.py fixtures/square.csv
```

```text
peak_A=0/0.000 lost=0 full=4C,32J hold=4C,32J fixed=4C,32J PASS
```

### gap.csv (exit 1)

```sh
python3 -B src/telemetry.py fixtures/gap.csv
```

```text
peak_A=0/0.000 lost=1 full=4C,32J hold=4C,32J fixed=1C,8J FAIL fixed-bias
```

### smooth.csv (exit 1)

```sh
python3 -B src/telemetry.py fixtures/smooth.csv
```

```text
peak_A=1/0.250 lost=0 full=4C,32J hold=4C,32J fixed=4C,32J FAIL hidden-error
```
