"""Offline exercise. Inputs and timing are synthetic."""
import csv
import sys
from decimal import Decimal
from statistics import mean


LIMIT = Decimal("0.8")
TOLERANCE = Decimal("0.000001")


def check(rows):
    errors = []
    base, trial, margins, deviations = [], [], [], []
    for expected, row in enumerate(rows, 1):
        tick = int(row["tick"])
        if tick != expected:
            errors.append(f"row {expected} missing or out of order")
        ref, value = Decimal(row["reference"]), Decimal(row["candidate"])
        if not (ref.is_finite() and value.is_finite()):
            return [f"tick {tick} nonfinite result"]
        delta = abs(value - ref)
        deviations.append(delta)
        if delta > TOLERANCE:
            errors.append(f"tick {tick} error {delta} exceeds tolerance")
        if (ref >= LIMIT) != (value >= LIMIT):
            errors.append(f"tick {tick} limiter branch changed")
        budget = int(row["budget"])
        for key, times in (("base_ticks", base), ("trial_ticks", trial)):
            elapsed = int(row[key])
            times.append(elapsed)
            if elapsed < 0 or elapsed >= budget:
                errors.append(f"tick {tick} {key}={elapsed} outside [0,{budget})")
        margins.append(budget - trial[-1])
    print(f"means={mean(base):.2f}/{mean(trial):.2f} "
          f"trial_min_slack={min(margins)} max_error={max(deviations):.7f}")
    return errors


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8") as stream:
        data = list(csv.DictReader(stream))
    errors = check(data) if data else ["no records"]
    for error in errors:
        print("FAIL", error)
    if not errors:
        print("PASS")
    sys.exit(int(bool(errors)))
