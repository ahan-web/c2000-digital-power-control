# Locate the first incorrect CV decision

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Digital Power Control on the TMS320F28377D · 27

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
