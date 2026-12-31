"""Steady-state voltage check for an ideal buck in continuous conduction."""
import csv
from decimal import Decimal
import sys


TOLERANCE_V = Decimal("0.001")


def check(vin, duty, target):
    if vin <= 0 or not 0 < duty < 1:
        raise ValueError("Require positive input and duty strictly between 0 and 1")
    output = vin * duty
    error = output - target
    return output, error, abs(error) <= TOLERANCE_V


def main(path):
    passed = True
    with open(path, newline="") as stream:
        for row in csv.DictReader(stream):
            values = (Decimal(row[key]) for key in ("input_V", "duty", "target_V"))
            output, error, ok = check(*values)
            reason = "PASS" if ok else "FAIL outside voltage tolerance"
            print(f"{row['case']} output={output:.4f} V error={error:+.4f} V {reason}")
            passed &= ok
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
