"""Compare synthetic observations with a discrete fault response policy."""
import argparse
import csv


def replay(rows):
    if not rows:
        raise ValueError("empty observation window")
    phase, cause, heartbeat = "idle", "-", None
    history = []
    for t, row in enumerate(rows):
        if int(row["tick"]) != t:
            raise ValueError("need consecutive ticks from zero")
        action = row["request"]
        if action not in {"-", "start", "pause", "resume", "finish", "reset"}:
            raise ValueError("unknown request")
        if any(row[key] not in {"0", "1"} for key in ("beat", "oc", "permit")):
            raise ValueError("expected binary flags")
        if row["beat"] == "1":
            heartbeat = t
        expired = heartbeat is None or t - heartbeat >= 3
        fault = "current" if row["oc"] == "1" else "silence" if expired else "-"
        if fault != "-":
            if phase != "locked":
                cause = fault
                history.append(f"{cause}@{t}")
            phase = "locked"
        elif phase == "locked":
            if action == "reset":
                phase, cause = "idle", "-"
        elif action == "finish":
            phase = "idle"
        elif action == "pause" and phase == "run":
            phase = "paused"
        elif (action, phase) in {("start", "idle"), ("resume", "paused")}:
            phase = "run"

        expected = {"cause": cause, "phase": phase, "permit": str(int(phase == "run"))}
        for key, value in expected.items():
            if row[key] != value:
                return False, (f"tick={t} {key} expected={value} observed={row[key]} "
                               f"first={','.join(history) or '-'}")
    return True, f"ticks={len(rows)} first={','.join(history) or '-'} end={phase}"


def read(path):
    with open(path, newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace")
    ok, detail = replay(read(parser.parse_args().trace))
    print("PASS" if ok else "FAIL", detail)
    raise SystemExit(int(not ok))
