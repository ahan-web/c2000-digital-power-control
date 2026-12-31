"""Audit one synthetic cycle on a common integer clock."""
import argparse
import csv


FIELDS = ("host", "receive", "adopt", "sample", "reference", "fault",
          "effort", "limit", "write", "load", "report")


def reconstruct(rows):
    events = {row["event"]: row for row in rows}
    if len(events) != len(rows) or set(events) != set(FIELDS):
        return False, "UNKNOWN incomplete-or-ambiguous-events"
    for name in FIELDS:
        for key in ("tick", "channel", "generation", "value"):
            if events[name].get(key) in (None, "", "?"):
                return False, f"UNKNOWN missing={name}.{key}"
        if (events[name]["generation"] == "-") != (name in ("sample", "fault")):
            return False, f"UNKNOWN invalid-generation={name}"
    t = {name: int(row["tick"]) for name, row in events.items()}
    v = {name: int(row["value"]) for name, row in events.items()}
    ordered = ("host", "receive", "adopt", "reference", "effort", "write")
    if (any(t[a] >= t[b] for a, b in zip(ordered, ordered[1:]))
            or t["sample"] > t["reference"] or t["fault"] != t["reference"]
            or t["limit"] != t["effort"] or t["effort"] >= t["load"]
            or max(t["write"], t["load"]) >= t["report"]):
        return False, "UNKNOWN inconsistent-clock"

    issues = []

    def check(event, condition, reason):
        if not condition:
            issues.append((t[event], reason))

    host = events["host"]
    for name in FIELDS:
        check(name, events[name]["channel"] == host["channel"], name + "-channel")
        if name not in ("sample", "fault"):
            check(name, events[name]["generation"] == host["generation"], name + "-generation")
    for name in ("receive", "adopt", "reference"):
        check(name, v[name] == v["host"], name + "-target")
    age = t["reference"] - t["sample"]
    check("reference", age <= 2, "stale-sample")
    check("fault", v["fault"] == 0, "fault-in-run")
    check("effort", v["effort"] == 2 * (v["reference"] - v["sample"]), "arithmetic")
    check("limit", v["limit"] == max(-3, min(3, v["effort"])), "limit")
    expected_compare = 10 + v["limit"]
    check("write", v["write"] == expected_compare, "compare")
    slack = t["load"] - t["write"]
    check("load", slack > 0, "deadline")
    check("load", v["load"] == expected_compare, "active-compare")
    check("report", v["report"] == v["sample"], "report-feedback")
    if issues:
        issues.sort(key=lambda item: item[0])
        first = issues[0][0]
        reasons = ",".join(reason for tick, reason in issues if tick == first)
        return False, f"FAIL first={first} reason={reasons} age={age} slack={slack}"
    return True, (f"PASS channel={host['channel']} generation={host['generation']} "
                  f"age={age} slack={slack} active={v['load']} feedback={v['report']}A")


def read(path):
    with open(path, newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace")
    ok, detail = reconstruct(read(parser.parse_args().trace))
    print(detail)
    raise SystemExit(int(not ok))
