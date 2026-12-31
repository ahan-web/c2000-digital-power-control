"""One-pole acquisition, a block mean and separate deterministic and RMS budgets."""
import argparse
import csv
import math
from pathlib import Path

TAU_US = 0.1
HALF_LSB = 4096000 / 2**19
SLOPE = {"CC": 0.2, "CV": 0.5}  # V/A or V/V
LIMIT = {"CC": 250, "CV": 100}  # uA or uV
PERIOD_US = 2
APPLY_US = 1


def budget(channel, previous, target, reference, acquisition, count):
    decay = math.exp(-acquisition / TAU_US)
    first = (previous - target) * decay
    bias = sum(first * decay**k for k in range(count)) / count
    slope = SLOPE[channel]
    # Input-referred allocations in uV for offset, gain, reference, shunt and drift.
    fixed = 10 + 8 + 6 + (5 + 4 if channel == "CC" else 0)
    bound = (fixed + HALF_LSB + abs(bias)) / slope
    rms = math.hypot(3, 4) / math.sqrt(count) / slope
    age = (count - 1) * PERIOD_US + APPLY_US
    flags = []
    if abs(first) > HALF_LSB:
        flags.append("settling")
    if bound > LIMIT[channel]:
        flags.append("budget")
    if age > 8:
        flags.append("age")
    # Compare only the signed settling contribution to the target and threshold.
    if channel == "CV" and target < reference <= target + bias:
        flags.append("early-CV")
    if channel == "CC" and abs(reference - target - bias) / slope > LIMIT[channel]:
        flags.append("CC-error")
    return first, bias / slope, bound, rms, age, flags


def main():
    cases = {"clean": (1.3, 4), "short": (0.8, 4), "long": (1.3, 8)}
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=cases)
    args = parser.parse_args()
    failed = False
    with (Path(__file__).parents[1] / "fixtures/settle.csv").open() as data:
        for row in csv.DictReader(data):
            channel = row["channel"]
            levels = [int(row[k]) for k in ("previous_uV", "target_uV", "reference_uV")]
            first, bias, bound, rms, age, flags = budget(channel, *levels, *cases[args.case])
            failed |= bool(flags)
            print(f"{channel} first={first:+.3f} bias={bias:+.3f} bound={bound:.3f} "
                  f"rms={rms:.3f} age={age} {','.join(flags) or 'ok'}")
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
