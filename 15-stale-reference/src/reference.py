"""One transition. Row order breaks ties. All numbers are invented."""
import csv
import sys
from typing import NamedTuple


class Target(NamedTuple):
    step: str
    mode: str
    value: int

    def __str__(self):
        return f"{self.step}/{self.mode}/{self.value}"


def replay(rows, policy):
    active = shadow = wanted = procedure = shared = None
    expected = ["end", "wait", "request", "accept", "receive", "adopt",
                "read", "load", "repair", "read", "load"]
    previous = -1
    first = ""
    log = []

    def gap(detail):
        message = f"unknown: {detail}"
        return f"{first} / {message}" if first else message

    for tick, event, step, mode, value in rows:
        t = int(tick)
        if t < previous:
            return log, gap("time reversal")
        previous = t
        if event != "delayed":
            if not expected or event != expected[0]:
                missing = expected[0] if expected else "end of file"
                return log, gap(f"expected {missing} before {event}")
            expected.pop(0)
        elif not wanted:
            return log, gap("unexpected delayed write")

        data = None
        if event in ("end", "wait", "request", "accept", "receive", "adopt", "delayed"):
            if step in ("", "-", "HOLD") or mode in ("", "-") or value in ("", "-"):
                return log, gap(f"incomplete {event}")
            data = Target(step, mode, int(value))
        elif event == "load" and step not in ("-", "HOLD"):
            return log, gap("invalid load")
        if event in ("end", "wait"):
            active = shared = data
        elif event == "request":
            wanted = data
        elif event in ("accept", "receive"):
            if data != wanted and not first:
                first = f"t={t} {event} saw {data}"
        elif event == "adopt":
            procedure = shared = data
            if data != wanted and not first:
                first = f"t={t} procedure saw {data}"
        elif event == "delayed":
            if policy == "rewrite":
                shared = data
        elif event == "read":
            shadow = shared
            data = shadow
        elif event == "load":
            if step != "HOLD":
                active = shadow
            data = active
        elif event == "repair" and policy == "rewrite":
            shared = procedure
        if event in ("read", "load"):
            log.append(f"t={t} {event}={data}")
            if data != wanted and not first:
                first = f"t={t} {event} saw {data}"
    if expected:
        return log, gap(f"missing {expected[0]}")
    return log, first


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser()
    parser.add_argument("path")
    parser.add_argument("policy", choices=["rewrite", "snapshot"])
    args = parser.parse_args()
    with open(args.path, encoding="ascii", newline="") as file:
        reader = csv.reader(file)
        next(reader, None)
        trace, problem = replay(reader, args.policy)
    if trace:
        print(" | ".join(trace))
    print("FAIL " + problem if problem else "PASS both ticks agree")
    sys.exit(int(bool(problem)))
