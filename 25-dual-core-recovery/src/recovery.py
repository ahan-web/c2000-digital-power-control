"""Replay one proposed update, taking a separate reset snapshot after each event."""
import json
import sys
from pathlib import Path


def snapshots(case):
    candidate = case["candidate"]
    received = set()
    verified = set()
    ready = set()
    trial = False
    record = "empty"
    yield record
    for action in case["events"]:
        if record == "sealed":
            raise ValueError("event after seal")
        if action in ("receive1", "receive2") and not trial:
            cpu = int(action[-1])
            received.add(cpu)
            verified.discard(cpu)
        elif action in ("verify1", "verify2") and not trial:
            cpu = int(action[-1])
            if cpu not in received or not case["checks"][cpu - 1]:
                raise ValueError(f"CPU{cpu} verification unavailable")
            verified.add(cpu)
        elif action == "trial" and not trial:
            if verified != {1, 2} or candidate not in case["allowed"]:
                raise ValueError("trial requires a verified compatible pair")
            trial = True
        elif action in ("ready1", "ready2") and trial:
            ready.add(int(action[-1]))
        elif action == "begin" and ready == {1, 2} and record == "empty":
            record = "partial"
        elif action == "seal" and record == "partial":
            record = "sealed"
        else:
            raise ValueError(f"invalid transition {action}")
        yield record


def audit(case):
    old = case["previous"]
    pairs = [case["candidate"], *case["allowed"]]
    if old is not None:
        pairs.append(old)
    for pair in pairs:
        if (not isinstance(pair, list) or len(pair) != 2
                or not all(isinstance(tag, str) and tag for tag in pair)):
            raise ValueError("need two image identities per pair")
    if old is not None and old not in case["allowed"]:
        raise ValueError("previous pair outside compatibility list")
    records = list(snapshots(case))
    if len(records) != len(case["claims"]):
        raise ValueError("need one claim per reset boundary")
    decisions = []
    for cut, (state, claim) in enumerate(zip(records, case["claims"])):
        selected = case["candidate"] if state == "sealed" else old
        replies = case["restart"].get(str(cut), [])
        decision = "WAIT"
        if selected is not None and replies == selected:
            decision = "+".join(selected)
        decisions.append(decision)
        if claim != decision:
            raise ValueError(f"cut={cut} record={state} expected={decision} claimed={claim}")
    return " ".join(f"{cut}={pair}" for cut, pair in enumerate(decisions))


if __name__ == "__main__":
    try:
        print("PASS", audit(json.loads(Path(sys.argv[1]).read_text())))
    except ValueError as error:
        print("FAIL", error)
        sys.exit(1)
