# Separate acquisition error, noise and sample age

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Digital Power Control on the TMS320F28377D · 29

## Host C11 lab · Follow the residual across acquisitions

[Source](src/settle.c) · [Types](src/settle.h) · [Tests](tests/test_settle.c)

The first residual is in ADC µV. The signed mean becomes µA for CC or terminal µV for CV. Doubling the block lowers RMS noise but raises the oldest sample age from 7 to 15 µs.

Run this block here on a Unix-like host with C11, 16- and 32-bit integer types and NaN support. The C program embeds the synthetic inputs as typed records. Python reads the editable fixtures separately.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-29.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"             # exit 0, four rows ending in ok, age=7
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"        # silent on success, exit 0
    "$out/lab" --fault     # exit 1, CC-error and early-CV on different rows
)
```

The four transitions cover all three Python schedules, clean, short (`--fault`) and `long`. The C model accepts 0–2 µs acquisition windows and nonzero 16-bit counts. It carries the residual forward by multiplication. Host `double` and library math establish no C28x precision or execution-time guarantee.

## Python exercise

[Four transitions](fixtures/settle.csv) give the previous input, new target and comparison level, all referred to the ADC in µV. [The model](src/settle.py) leaves the target constant for a block of samples and retains the previous residual between acquisitions. [Tests](tests/test_settle.py) isolate sign, step size, delay and the no-step case.

Assume a 4.096 V span, 18 bits and a time constant of 0.1 µs. The first absolute residual must be at most 7.8125 µV. The deterministic bound must be at most 250 µA in CC or 100 µV at the terminals in CV. The oldest sample may be at most 8 µs old at application. A CC error above 250 µA or a premature upward CV crossing in the bias-only calculation also fails. Positive current means charge into the positive terminal.

Clean uses 1.3 µs per acquisition and four samples. Short uses 0.8 µs and four. Long uses 1.3 µs and eight. The period stays at 2 µs and application follows the last sample by 1 µs.

## Run locally

Use Python 3.8 or later with its standard library. Run each command independently from this directory. The fixtures are synthetic. The only input is a local CSV file.

~~~sh
python3 -B -m unittest discover -s tests -v
~~~

Expect five passing tests and exit 0. The following transcript includes exit codes for the supplied cases. Exit 1 indicates a failed check.

~~~text
$ python3 -B src/settle.py clean
CC first=+0.023 bias=+0.028 bound=204.091 rms=12.500 age=7 ok
CC first=+1.808 bias=+2.260 bound=206.323 rms=12.500 age=7 ok
CV first=+1.808 bias=+0.904 bound=64.529 rms=5.000 age=7 ok
CV first=-1.808 bias=-0.904 bound=64.529 rms=5.000 age=7 ok
(exit 0)

$ python3 -B src/settle.py short
CC first=+3.355 bias=+4.195 bound=208.257 rms=12.500 age=7 ok
CC first=+268.370 bias=+335.575 bound=539.638 rms=12.500 age=7 settling,budget,CC-error
CV first=+268.370 bias=+134.230 bound=197.855 rms=5.000 age=7 settling,budget,early-CV
CV first=-268.370 bias=-134.230 bound=197.855 rms=5.000 age=7 settling,budget
(exit 1)

$ python3 -B src/settle.py long
CC first=+0.023 bias=+0.014 bound=204.077 rms=8.839 age=15 age
CC first=+1.808 bias=+1.130 bound=205.193 rms=8.839 age=15 age
CV first=+1.808 bias=+0.452 bound=64.077 rms=3.536 age=15 age
CV first=-1.808 bias=-0.452 bound=64.077 rms=3.536 age=15 age
(exit 1)
~~~

## Interpretation and limits

First is signed ADC residual in µV. Bias, bound and RMS use µA for CC or terminal µV for CV. Age is in µs. Sensitivities are 0.2 V/A and 0.5 V/V. Each acquisition multiplies the remaining error by exp(−acquisition / 0.1) with times in µs. No further decay occurs between windows.

The bound sums absolute ADC allocations of 10, 8 and 6 µV for offset, gain and reference, another 5 and 4 µV for shunt tolerance and thermal shift in CC, half a code and the absolute mean residual. RMS combines independent 3 and 4 µV sources and scales by the square root of the block length in the denominator. It is reported separately. The 1.0 µs unit test with an 800 mV step fails the first-sample limit alone. Flags for CC error and early CV isolate settling alone. No noise realization, actual quantization, amplifier slew, charge injection or closed-loop trajectory is simulated.
