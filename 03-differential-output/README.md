# Can a Positive Voltage Difference Discharge a Battery?

[Article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

Each row supplies the common bus, two duty fractions, positive EMF, series resistance and inductance, initial current and a predicted steady direction. Use SI units as labeled. Current into the battery positive terminal is positive. Compare the decimal voltage difference exactly with the first row of the same group. Treat an absolute equilibrium current up to and including 0.001 A as zero for classification.

In a scratch copy increase only `duty_A` in the shift row by 0.001. The drift fixture makes that change. Its exact difference of 4.016 V fails the group check even though the direction stays the same. The printout rounds only after comparison. The fault table encodes the prediction from looking only at the positive difference. Slope is instantaneous at the stated initial current. The ideal bidirectional sources omit saturation, switching, isolation, chemistry, charge acceptance and the destination of energy.

## Reproduce locally

Use Python 3.8 or later with its standard library, from this folder. All inputs are synthetic. No device is involved. Run the commands after the dollar signs. The exit lines give expected process status.

```text
$ python3 -B src/difference.py fixtures/normal.csv
low delta=4.00 V steady=+0.500 A slope=+20.0 A/s charge PASS
high delta=4.00 V steady=-0.500 A slope=-28.0 A/s discharge PASS
shift delta=4.00 V steady=-0.500 A slope=-28.0 A/s discharge PASS
balance delta=4.00 V steady=+0.000 A slope=+0.0 A/s zero PASS
equal delta=0.00 V steady=-2.000 A slope=-80.0 A/s discharge PASS
exit 0

$ python3 -B src/difference.py fixtures/fault.csv
positive_only delta=4.00 V steady=-0.500 A slope=-28.0 A/s discharge FAIL predicted charge
exit 1

$ python3 -B src/difference.py fixtures/drift.csv
high delta=4.00 V steady=-0.500 A slope=-28.0 A/s discharge PASS
drift delta=4.02 V steady=-0.492 A slope=-27.7 A/s discharge FAIL difference changed
exit 1
```

## Check the boundaries

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 6 tests and OK. See [source](src/difference.py), [inputs](fixtures/) and [tests](tests/test_difference.py). Use complete nonempty tables in the supplied schema. Malformed files fall outside this exercise.
