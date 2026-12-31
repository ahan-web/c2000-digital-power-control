# Recover signed current from an unsigned code

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Digital Power Control on the TMS320F28377D · 26

## Host C11 lab · Keep the unsigned code and check its sign after decoding

[Source](src/shunt.c) · [Types](src/shunt.h) · [Tests](tests/test_shunt.c)

The inverse always uses nominal gain and bias. A reversed input leaves zero unchanged, so include both current directions. A rail code withholds feedback.

Run this block here on a Unix-like host with C11, `uint16_t` and NaN support. The C program embeds the synthetic inputs as typed records. Python reads the editable fixtures separately.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-26.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"             # exit 0, holdout code=2295 feedback=+1.235 A ok
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"        # silent on success, exit 0
    "$out/lab" --fault     # exit 1, charge code=1248 feedback=-4.000 A polarity
)
```

All five points match the Python cases for clean, reverse (`--fault`), `offset` and `overdrive`. Ties to even apply to the computed ratio. Binary rounding can move a nominal half step to one side. This host model uses `double` and NaN for invalid feedback. Recheck C28x floating-point precision and ADC format separately.

## Python exercise

[Reference currents](fixtures/shunt.csv) drive a [forward model and decoder](src/shunt.py). [Tests](tests/test_shunt.py) cover sign, rounding, tolerance and endpoints.

Positive current enters the battery's positive terminal. Assume 5 mΩ, gain 40, bias 2.048 V and a fictitious 12-bit span of 4.096 V. Round to the nearest 1 mV with ties to even. The inverse always uses nominal values. Require absolute error at most 2.5 mA with 1e-12 A floating-point slack and require the correct sign outside the ±2.5 mA zero band. End codes are invalid by policy.

## Run locally

Use Python 3.8 or later with its standard library. Run each command independently from this directory. The fixtures are synthetic. The only input is a local CSV file.

~~~sh
python3 -B -m unittest discover -s tests -v
~~~

Expect five passing tests and exit 0. The following transcript includes exit codes for the supplied cases. Exit 1 indicates a failed check.

~~~text
$ python3 -B src/shunt.py clean
zero code=2048 feedback=+0.000 A ok
charge code=2848 feedback=+4.000 A ok
discharge code=1248 feedback=-4.000 A ok
holdout code=2295 feedback=+1.235 A ok
near_zero code=2045 feedback=-0.015 A ok
(exit 0)

$ python3 -B src/shunt.py reverse
zero code=2048 feedback=+0.000 A ok
charge code=1248 feedback=-4.000 A polarity
discharge code=2848 feedback=+4.000 A polarity
holdout code=1801 feedback=-1.235 A polarity
near_zero code=2051 feedback=+0.015 A polarity
(exit 1)

$ python3 -B src/shunt.py offset
zero code=2056 feedback=+0.040 A zero-offset
charge code=2856 feedback=+4.040 A magnitude
discharge code=1256 feedback=-3.960 A magnitude
holdout code=2303 feedback=+1.275 A magnitude
near_zero code=2053 feedback=+0.025 A polarity
(exit 1)

$ python3 -B src/shunt.py overdrive
zero code=2048 feedback=+0.000 A ok
charge code=4095 feedback=invalid rail
discharge code=0 feedback=invalid rail
holdout code=2790 feedback=+3.710 A magnitude
near_zero code=2040 feedback=-0.040 A magnitude
(exit 1)
~~~

## Interpretation and limits

Reverse flips polarity. Offset adds 8 mV. Overdrive triples only the forward gain. Look at the zero row before interpreting a sign failure near zero. A sign mismatch alone cannot identify a wiring fault. The independent 1.237 A point was never used to choose a correction.

No amplifier output limit, common-mode behavior, drift history, noise or control dynamics is simulated. The 12-bit quantizer is a convenient example independent of any MCU mode.
