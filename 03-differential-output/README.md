# Can a Positive Voltage Difference Discharge a Battery?

[Article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host exercise

[Source](src/difference.c) · [Types](src/difference.h) · [Tests](tests/test_difference.c)

A positive 4 V difference still gives −0.5 A at 5 V opposing EMF. Discharge describes equilibrium even though current starts at +0.2 A with slope −28 A/s. The default passes five rows. With `--fault` a sign-only prediction gives `discharge FAIL predicted charge`. Try `--drift` for `FAIL difference changed` (exit 1) even though the direction still matches.

C and Python agree across eight rows on voltage, equilibrium, slope, direction and group checks. Use mV, duty in thousandths, milliohms, mH and mA. Integer microvolts preserve group equality and the inclusive 1 mA band. C28x deployments would need a separate arithmetic cost and precision check. These are ideal sources without switching dynamics.

Run here with the built-in synthetic records, without Python or an SDK. Use a host with 32-bit and 64-bit exact-width integers. Compare the results with the [fixtures](fixtures/) and Python runs below. The default and tests exit 0. The last command intentionally exits 1.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-03.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## Python reference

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
