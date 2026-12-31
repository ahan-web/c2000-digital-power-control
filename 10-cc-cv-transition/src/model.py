"""Replay a step-local voltage takeover policy."""
import argparse
import csv
from decimal import Decimal


def transitions(rows, fault=None):
    previous, active, x = None, False, Decimal(0)
    for k, (step, direction, target, sense, cc, owner, expected) in enumerate(rows):
        target, sense, cc = map(Decimal, (target, sense, cc))
        sign = {"charge": 1, "discharge": -1}[direction]
        entry = step != previous
        if entry and fault != "stale":
            active = False
        previous = step
        distance = sign * (sense - target)
        if fault == "reverse":
            distance *= -1
        event = not active and distance >= (-Decimal("0.05") if entry else 0)
        if event:
            active = True
            x = 0 if fault == "cold" else cc + sense
        elif active:
            x += (target - sense) / 2
        ref = min(abs(cc), max(-abs(cc), x - sense)) if active else cc
        yield k, step, event, "CV" if active else "CC", ref, owner, Decimal(expected)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv")
    parser.add_argument("--fault", choices=["reverse", "stale", "cold"])
    args = parser.parse_args()
    with open(args.csv, newline="") as stream:
        rows = csv.reader(stream)
        next(rows, None)
        rows = list(rows)
        if not rows:
            print("FAIL empty trace")
            return 1
        for k, step, event, mode, ref, owner, expected in transitions(rows, args.fault):
            print(f"k={k} step={step} event={int(event)} {mode} {ref:.3f} A")
            if mode != owner:
                print(f"FAIL k={k} owner={mode} expected={owner}")
                return 1
            if ref != expected:
                issue = "first CV reference" if event else "reference"
                print(f"FAIL k={k} {issue} expected={expected:.3f} A")
                return 1
    print("PASS ownership and reference")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
