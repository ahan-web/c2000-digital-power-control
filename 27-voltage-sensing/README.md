# Locate the first incorrect CV decision

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Digital Power Control on the TMS320F28377D · 27

## Host C11 lab · Preserve the first wrong decision

[Source](src/voltage.c) · [Types](src/voltage.h) · [Tests](tests/test_voltage.c)

Lead resistance raises the first two readings by 60 mV without changing the decision. At tick 2 the feedback crosses 4200 mV early. Agreement at tick 3 leaves that first failure intact.

Run this block here on a Unix-like host with C11, 16- and 32-bit integer types and NaN support. The C program embeds the synthetic inputs as typed records. Python reads the editable fixtures separately.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-27.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"             # exit 0, first_failure=none
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"        # silent on success, exit 0
    "$out/lab" --fault     # exit 1, early-CV at tick 2, first_failure=2
)
```

All four rows are covered for clean, lead (`--fault`) and `lift` as in Python. Row indices are the consecutive ticks here. The C input uses integer milliohms, so 60 means 0.06 Ω. Both taps are known in this model. A single C28x ADC result cannot establish both tap limits, and the host uses NaN for unavailable feedback.

## Python exercise

Each [row](fixtures/voltage.csv) supplies a tick, two battery potentials in mV and a current in mA. [The comparator](src/voltage.py) uses positive current for charge into the positive terminal. [Tests](tests/test_voltage.py) check equality, common shifts, distinct range guards and an error that leaves the comparator unchanged.

The synthetic front end accepts both taps in 0–8000 mV, their average in 1000–6000 mV and output in 200–3100 mV. ADC input must be in 0–3000 mV. All limits are inclusive. Use output = 500 + 0.5 × tap difference, then undo the transformation exactly. Compare each result to the charging boundary of 4200 mV with equality included.

## Run locally

Use Python 3.8 or later with its standard library. Run each command independently from this directory. The fixtures are synthetic. The only input is a local CSV file.

~~~sh
python3 -B -m unittest discover -s tests -v
~~~

Expect six passing tests and exit 0. The following transcript includes exit codes for the supplied cases. Exit 1 indicates a failed check.

~~~text
$ python3 -B src/voltage.py clean
tick=0 terminal=4000 common=3200 feedback=4000 agree
tick=1 terminal=4000 common=5400 feedback=4000 agree
tick=2 terminal=4100 common=5650 feedback=4100 agree
tick=3 terminal=4200 common=5850 feedback=4200 agree
first_failure=none
(exit 0)

$ python3 -B src/voltage.py lead
tick=0 terminal=4000 common=3230 feedback=4060 agree
tick=1 terminal=4000 common=5430 feedback=4060 agree
tick=2 terminal=4100 common=5710 feedback=4220 early-CV
tick=3 terminal=4200 common=5850 feedback=4200 agree
first_failure=2
(exit 1)

$ python3 -B src/voltage.py lift
tick=0 terminal=4000 common=3900 feedback=4000 agree
tick=1 terminal=4000 common=6100 feedback=invalid tap-range
tick=2 terminal=4100 common=6350 feedback=invalid tap-range
tick=3 terminal=4200 common=6550 feedback=invalid tap-range
first_failure=1
(exit 1)
~~~

## Interpretation and limits

Lead adds current times 0.06 Ω to the positive tap only. Lift moves both nodes up 700 mV. The first failed range check takes priority. An invalid sample or disagreement with the true terminal comparator fails the run. Agreement is an exact Boolean test, independent of voltage accuracy.

The negative-current unit test checks only how a signed shift affects the upward comparator. No ADC rounding, hysteresis, latched mode change, or discharge sequence is modeled. The window on the average is an assumed system limit, separate from individual op amp pin limits.
