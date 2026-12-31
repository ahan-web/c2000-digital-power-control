"""Replay a report-driven feedback selector using virtual channel updates."""
import argparse
import csv
from collections import deque
from math import isclose


def replay(rows, cascade=False, fixed_gain=False):
    history = deque([0.0] * 3, maxlen=3)
    state = total = 0.0
    reports = 0
    for index, row in enumerate(rows):
        sample = float(row["A"])
        state += 0.5 * (sample - state)
        history.append(state if cascade else sample)
        early = reports < 2
        feedback = sum(history) / len(history) if early else state
        gain = 0.25 if early or fixed_gain else 0.5
        total += gain * (6 - feedback)
        yield index, reports, state, feedback, gain, total
        reports += int(row["report_after"])


def check(rows, cascade=False, fixed_gain=False):
    first = crossing = None
    for n, count, state, value, gain, total in replay(rows, cascade, fixed_gain):
        expected = float(rows[n]["expected_A"])
        if first is None and not isclose(value, expected, rel_tol=0, abs_tol=1e-9):
            first = f"n={n} expected={expected:g} got={value:g} A"
        if crossing is None and value >= 3:
            crossing = n
        print(f"{n} reports={count} LP={state:g} feedback={value:g} "
              f"k={gain:g} sum={total:.10g}")
    step, = [n for n, row in enumerate(rows) if int(row["step"])]
    delay = None if crossing is None else crossing - step
    print(f"half_delay={delay} updates")
    expected_crossing = next((n for n, r in enumerate(rows) if float(r["expected_A"]) >= 3), None)
    if first or crossing != expected_crossing:
        print("FAIL", first or "half-delay mismatch")
        return 1
    print("PASS")
    return 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("trace")
    parser.add_argument("--cascade", action="store_true")
    parser.add_argument("--fixed-gain", action="store_true")
    args = parser.parse_args()
    with open(args.trace, newline="") as stream:
        data = list(csv.DictReader(stream))
    raise SystemExit(check(data, args.cascade, args.fixed_gain))
