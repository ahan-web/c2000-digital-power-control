"""One simulated outbound slot. Times are integer ticks."""
import csv
import sys

ACK_LIMIT = 3
POLL_BUDGET = 2


def replay(rows):
    epoch = 1
    slot = None
    copied = False
    polls = 0
    start = previous = -1
    used = set()
    deferred = set()
    log = []
    for tick, action, tag in rows:
        t = int(tick)
        if t < previous:
            return log, "time reversal"
        previous = t
        if slot and t - start > ACK_LIMIT:
            reason = "late ACK" if action == "ack" and slot == tag else "release deadline exceeded"
            return log, f"{reason} {slot} age={t-start}"
        if action == "reset":
            epoch += 1
            slot = None
            deferred.clear()
            log.append(f"epoch={epoch}")
        elif action == "offer":
            session, _, request = tag.partition(".")
            if session != str(epoch) or not request or "." in request or tag in used:
                return log, f"invalid tag {tag}"
            if slot:
                deferred.add(tag)
                log.append(f"busy {tag}")
            else:
                used.add(tag)
                deferred.discard(tag)
                slot, start, copied, polls = tag, t, False, 0
                log.append(f"publish {slot}")
        elif action == "copy" and slot == tag and not copied:
            copied = True
            log.append(f"copy {tag}")
        elif action == "ack":
            if slot != tag:
                return log, f"stale ACK {tag} slot={slot}"
            if not copied:
                return log, f"early ACK {tag}"
            log.append(f"release {slot}")
            slot = None
        elif action == "poll" and slot == tag:
            polls += 1
            if polls >= POLL_BUDGET:
                return log, f"poll budget exhausted slot={slot}"
        else:
            return log, f"unexpected {action} {tag}"
    if slot or deferred:
        return log, "unfinished transfer"
    if not used:
        return log, "no traffic"
    return log, ""


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="ascii") as file:
        reader = csv.reader(file)
        next(reader, None)
        history, error = replay(reader)
    print(" | ".join(history))
    print("FAIL " + error if error else "PASS idle")
    sys.exit(int(bool(error)))
