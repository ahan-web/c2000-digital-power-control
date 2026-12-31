"""Offline exercise. Inputs and timing are synthetic."""
import csv
import sys


# True means that the body diode points from left to right.
DIODES = {"single": (True,), "source": (False, True), "drain": (True, False)}
DEMAND = {"forward": (True, False), "both": (True, True), "neither": (False, False)}


def check(rows):
    errors = []
    for row in rows:
        layout = row["layout"]
        states = [row["q1"], row["q2"]]
        if layout == "single" and states[1] == "na":
            states.pop()
        directions = DIODES[layout]
        if len(states) != len(directions) or set(states) - {"off", "on", "short"}:
            errors.append(layout + " path unknown from device evidence")
            continue
        paths = []
        for forward in (True, False):
            paths.append(all(state in ("on", "short") or diode == forward
                             for state, diode in zip(states, directions)))
        print(f"{layout} {'/'.join(states)} LR={int(paths[0])} RL={int(paths[1])}")
        for label, actual, expected in zip(("LR", "RL"), paths, DEMAND[row["require"]]):
            if actual != expected:
                errors.append(f"{layout} {label} " + ("conducts" if actual else "blocked"))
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
