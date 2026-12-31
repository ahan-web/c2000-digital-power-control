"""Offline exercise. Inputs and timing are synthetic."""
import csv
import sys


def check(rows):
    errors = []
    if [int(r["slot"]) for r in rows] != list(range(len(rows))):
        return ["incomplete time record"]

    for row in rows:
        for key in ("event", "display", "read_a", "read_b"):
            if row[key] not in {"0", "1"}:
                return [f"invalid {key} bit"]

    def slots(key):
        return [int(r["slot"]) for r in rows if r[key] == "1"]

    events, display = slots("event"), slots("display")
    missed = sorted(set(events) - set(display))
    split = [b["slot"] for a, b in zip(rows, rows[1:])
             if a["foreground"] == b["foreground"] and
             any(a[k] != b[k] for k in ("timer", "serial", "pwm"))]
    a, b = slots("read_a"), slots("read_b")
    print(f"display={display} unseen={missed} split={','.join(split)} reads={a}/{b}")
    claims = {r["claim"] for r in rows}
    if "quiet" in claims and events:
        errors.append("quiet claim contradicted by time record")
    if "frozen" in claims and split:
        errors.append("peripheral advanced during foreground pause")
    if "pair" in claims and (len(a) != 1 or a != b):
        errors.append("pair lacks a common capture slot")
    if claims - {"observe", "quiet", "frozen", "pair"}:
        errors.append("unknown claim")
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
