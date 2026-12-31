"""Two ideal average sources in series with a battery, R and L."""
import csv
from decimal import Decimal
import sys


ZERO_A = Decimal("0.001")


def evaluate(bus, a, b, emf, resistance, inductance, initial):
    if min(bus, emf, resistance, inductance) <= 0 or not (0 <= a <= 1 and 0 <= b <= 1):
        raise ValueError("check positive parameters and duty bounds")
    delta = bus * (a - b)
    current = (delta - emf) / resistance
    slope = (delta - emf - resistance * initial) / inductance
    direction = "zero" if abs(current) <= ZERO_A else "charge" if current > 0 else "discharge"
    return delta, current, slope, direction


def main(path):
    differences = {}
    passed = True
    with open(path, newline="") as stream:
        for row in csv.DictReader(stream):
            fields = ("bus_V", "duty_A", "duty_B", "emf_V", "R_ohm", "L_H", "initial_A")
            delta, current, slope, actual = evaluate(*(Decimal(row[k]) for k in fields))
            reference = differences.setdefault(row["group"], delta)
            errors = []
            if delta != reference:
                errors.append("difference changed")
            if row["prediction"] != actual:
                errors.append("predicted " + row["prediction"])
            verdict = "FAIL " + ", ".join(errors) if errors else "PASS"
            print(f"{row['case']} delta={delta:.2f} V steady={current:+.3f} A "
                  f"slope={slope:+.1f} A/s {actual} {verdict}")
            passed &= not errors
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
