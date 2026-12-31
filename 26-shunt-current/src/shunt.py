"""Synthetic bidirectional shunt with an unsigned converter."""
import argparse
import csv
from pathlib import Path

OHM = 0.005
GAIN = 40
ZERO = 2.048
STEP = 0.001
MAX_CODE = 4095
LIMIT_A = 0.0025


def sample(current, polarity=1, drift=0, gain=GAIN):
    volts = ZERO + drift + polarity * current * OHM * gain
    code = round(volts / STEP)
    if code <= 0 or code >= MAX_CODE:
        return max(0, min(code, MAX_CODE)), None
    return code, (code * STEP - ZERO) / (GAIN * OHM)


def assess(reference, measured):
    if measured is None:
        return "rail"
    if abs(reference) > LIMIT_A and measured * reference <= 0:
        return "polarity"
    if abs(measured - reference) > LIMIT_A + 1e-12:
        return "zero-offset" if reference == 0 else "magnitude"
    return "ok"


def main():
    injections = {"clean": {}, "reverse": {"polarity": -1},
                  "offset": {"drift": 0.008}, "overdrive": {"gain": 120}}
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=injections)
    args = parser.parse_args()
    failed = False
    with (Path(__file__).parents[1] / "fixtures/shunt.csv").open() as data:
        for row in csv.DictReader(data):
            ref = float(row["reference_A"])
            code, value = sample(ref, **injections[args.case])
            reason = assess(ref, value)
            failed |= reason != "ok"
            result = "invalid" if value is None else f"{value:+.3f} A"
            print(f"{row['point']} code={code} feedback={result} {reason}")
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
