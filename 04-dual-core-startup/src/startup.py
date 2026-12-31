"""Check a synthetic boot trace, given the expected boot generation."""
import csv
import sys


def check(events, generation):
    linked, copied, owners = set(), set(), set()
    booted = registered = enabled = ready = consumed = False
    for event, core, item, epoch in events:
        if int(epoch) != generation:
            return "stale " + event
        key = (core, item)
        if event == "link":
            linked.add(key)
        elif event == "copy":
            if key not in linked:
                return "missing run section for " + item
            copied.add(key)
        elif event == "owner" and item == "pwm":
            owners.add(core)
            if len(owners) > 1:
                return "conflicting PWM owners"
        elif (event, core, item) == ("boot", "CPU1", "peer"):
            booted = True
        elif (event, core, item) == ("ready", "CPU2", "host"):
            if not booted or key not in copied:
                return "peer not initialized"
            ready = True
        elif key == ("CPU1", "loop") and event == "register":
            registered = True
        elif key == ("CPU1", "loop") and event == "enable":
            if not registered or key not in copied or owners != {"CPU1"}:
                return "loop prerequisites missing"
            enabled = True
        elif key == ("CPU1", "loop") and event == "consume":
            if not ready:
                return "peer not ready"
            if not enabled:
                return "registered only" if registered else "loop not registered"
            consumed = True
        else:
            return "unexpected event"
    return None if consumed else "no consumption"


def main(path, generation):
    with open(path, newline="") as stream:
        rows = csv.reader(stream)
        next(rows)
        issue = check(rows, generation)
    print(f"epoch={generation} " + ("FAIL " + issue if issue else "PASS consumption allowed"))
    return int(issue is not None)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], int(sys.argv[2])))
