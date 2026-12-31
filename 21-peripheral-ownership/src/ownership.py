"""Validate a fictional two-resource startup trace in file order."""
import csv
import sys

# resource -> (pin and clock coordinator, service core)
PLAN = {"sample": ("CPU1", "CPU2"), "net": ("CPU1", "CM")}


def review(events):
    ready = {name: set() for name in PLAN}
    failures = []
    for step, event in enumerate(events, 1):
        name, actor, action = (event[k] for k in ("resource", "actor", "action"))
        coordinator, service = PLAN[name]
        seen = ready[name]
        actors = {"boot": service, "pins": coordinator, "clock": coordinator,
                  "buffer": service, "vector": service, "init": service,
                  "access": service, "irq": service}
        reason = ""
        if action == "init" and action in seen:
            reason = "duplicate init"
        elif actor != actors[action]:
            reason = f"expected {actors[action]} for {action}"
        elif action in ("buffer", "vector", "init", "access", "irq") and "boot" not in seen:
            reason = "service core offline"
        elif action == "init":
            missing = {"pins", "clock", "buffer"} - seen
            if missing:
                reason = "missing " + ",".join(sorted(missing))
        elif action in ("access", "irq") and "init" not in seen:
            reason = "before init"
        elif action == "irq" and "vector" not in seen:
            reason = "empty vector"
        if reason:
            failures.append(f"{step} {name} {actor} {reason}")
        else:
            seen.add(action)
    for name, seen in ready.items():
        if not {"access", "irq"} <= seen:
            failures.append(f"{name} incomplete service")
    return failures


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8") as stream:
        errors = review(csv.DictReader(stream))
    print("\n".join(errors) or "PASS sample=CPU2 net=CM")
    sys.exit(int(bool(errors)))
