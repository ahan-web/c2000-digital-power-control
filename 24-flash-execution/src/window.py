"""Examine one declared program interval and its evidence. No device interface."""
import json
import sys
from pathlib import Path


def audit(case):
    core = case["writer"]
    banks = {"CPU1": "A", "CPU2": "B"}
    bank = case["target"]
    if core not in banks or banks[core] != bank:
        raise ValueError("wrong bank for writer")
    if case["pump"] != [core]:
        raise ValueError("pump must belong to writer alone")
    if not case["clock_checked"] or not case["ecc_checked"]:
        raise ValueError("clock or ECC prerequisite missing")
    issue, ready, verify, accept = (case[k] for k in ("issue", "ready", "verify", "accept"))
    if not issue < ready < verify < accept:
        raise ValueError("require issue < ready < verify < accept")
    if not case["issued"] or not case["status_ok"]:
        raise ValueError("command or final status failed")
    roles = set()
    for tick, role, region in case["reads"]:
        if issue <= tick < ready:
            if region == bank:
                raise ValueError(f"tick={tick} {role} reads busy bank {bank}")
            if region != "ram":
                raise ValueError("writer path outside modeled RAM")
            roles.add(role)
    if not {"api", "caller", "wait"} <= roles:
        raise ValueError("missing writer path evidence")
    data, actual = case["expected"], case["readback"]
    if not data or len(data) != case["count32"] or len(actual) != len(data):
        raise ValueError("incomplete verification range")
    for index, (want, got) in enumerate(zip(data, actual)):
        if any(type(w) is not int or not 0 <= w < 2**32 for w in (want, got)):
            raise ValueError("invalid 32-bit word")
        if want != got:
            raise ValueError(f"word[{index}] expected={want} read={got}")
    return f"{core} bank={bank} busy=[{issue},{ready}) verified={len(data)} words32"


if __name__ == "__main__":
    try:
        print("PASS", audit(json.loads(Path(sys.argv[1]).read_text())))
    except ValueError as error:
        print("FAIL", error)
        sys.exit(1)
