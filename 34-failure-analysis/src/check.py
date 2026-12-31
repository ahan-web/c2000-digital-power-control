"""Offline exercise. Inputs and timing are synthetic."""
import csv
import sys
from collections import defaultdict


def first(rows):
    numeric = ("slot", "current", "voltage", "command", "applied")
    try:
        for row in rows:
            for key in numeric:
                int(row[key])
    except (TypeError, ValueError):
        return None, "invalid numeric field"
    if any(r[k] not in {"0", "1"} for r in rows for k in ("trip", "gate", "halt")):
        return None, "invalid status bit"
    if [int(r["slot"]) for r in rows] != list(range(len(rows))):
        return None, "gap or reorder"
    if any(r["source"] != "record" for r in rows):
        return None, "display-only evidence"
    if any(r["sync"] != "1" for r in rows):
        return None, "clock alignment unknown"
    if any(r["in_range"] != "1" for r in rows):
        return None, "sensor out of range"
    if any(r["final"] != "-" for r in rows[:-1]) or (rows[-1]["final"] or "").strip() in {"", "-"}:
        return None, "missing or misplaced terminal marker"
    for row in rows:
        hits = []
        if abs(int(row["current"])) >= 6:
            hits.append("I")
        if int(row["voltage"]) >= 8:
            hits.append("V")
        if hits:
            return "+".join(hits) + "@" + row["slot"], None
    return "none in window", None


def check(rows):
    cases = defaultdict(list)
    for row in rows:
        cases[row["case"]].append(row)
    errors = []
    for name, records in cases.items():
        hit, problem = first(records)
        print(f"{name} final={records[-1]['final']} first={hit or 'unknown'}")
        if problem:
            errors.append(f"{name} {problem}")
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
