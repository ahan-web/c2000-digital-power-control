"""Order one sample's events in integer ticks on a shared virtual clock."""
import csv
import sys


def inspect(events):
    t = {}
    for name, tick in events:
        if name in t:
            raise ValueError(f"duplicate {name}")
        t[name] = tick
    if not (t["trigger"] < t["hold"] < t["ready"]
            and t["hold"] <= t["entry"] <= t["read"] < t["write"]
            and t["trigger"] < t["load"] < t["edge"]):
        raise ValueError("inconsistent event order")
    read_slack = t["read"] - t["ready"]
    margin = t["load"] - t["write"]
    issues = []
    if read_slack < 0:
        issues.append("early read")
    if margin <= 0:
        issues.append("missed deadline")
    return sorted(t, key=t.get), read_slack, margin, issues


def main(path):
    with open(path, newline="") as stream:
        events = [(r["event"], int(r["tick"])) for r in csv.DictReader(stream)]
    order, read_slack, margin, issues = inspect(events)
    print(" ".join(order))
    print(f"read-ready={read_slack:+d} load-write={margin:+d} ticks")
    print("FAIL " + ", ".join(issues) if issues else "PASS")
    return int(bool(issues))


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
