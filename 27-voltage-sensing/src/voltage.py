"""Virtual terminal taps and a charging CV comparator, all voltages in mV."""
import argparse
import csv
from pathlib import Path

CV = 4200


def observe(plus, minus, current, lead_ohm=0):
    terminal = plus - minus
    tap = plus + current * lead_ohm
    common = (tap + minus) / 2
    output = 500 + 0.5 * (tap - minus)
    if not (0 <= tap <= 8000 and 0 <= minus <= 8000):
        return common, None, "tap-range"
    if not 1000 <= common <= 6000:
        return common, None, "common-range"
    if not 200 <= output <= 3100:
        return common, None, "output-range"
    if not 0 <= output <= 3000:
        return common, None, "adc-range"
    measured = (output - 500) / 0.5
    if measured >= CV > terminal:
        reason = "early-CV"
    elif measured < CV <= terminal:
        reason = "late-CV"
    else:
        reason = "agree"
    return common, measured, reason


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=["clean", "lead", "lift"])
    args = parser.parse_args()
    first = None
    with (Path(__file__).parents[1] / "fixtures/voltage.csv").open() as data:
        for row in csv.DictReader(data):
            tick, p, m, current = map(int, row.values())
            shift = 700 if args.case == "lift" else 0
            lead = 0.06 if args.case == "lead" else 0
            cm, value, reason = observe(p + shift, m + shift, current, lead)
            feedback = "invalid" if value is None else f"{value:.0f}"
            print(f"tick={tick} terminal={p-m} common={cm:.0f} feedback={feedback} {reason}")
            if first is None and reason != "agree":
                first = tick
    print("first_failure=" + ("none" if first is None else str(first)))
    return int(first is not None)


if __name__ == "__main__":
    raise SystemExit(main())
