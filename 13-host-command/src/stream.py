"""Replay a fictional ASCII stream. No sockets or control outputs."""
import csv
import sys


def parse(chunks):
    events, errors = [], []
    frame = ""
    noise = False
    for chunk in chunks:
        for char in chunk:
            if char == "~":
                if frame:
                    errors.append("truncated")
                frame = "~"
                noise = False
            elif not frame:
                if not noise:
                    noise = True
                    errors.append("noise")
            elif char == "!":
                body, check = frame[2:-2], frame[-2:]
                if not body or frame[1:2] != str(len(body)):
                    errors.append("length")
                elif check != f"{sum(map(ord, body)) % 256:02X}":
                    errors.append("checksum")
                elif body not in ("PA", "PB", "GO"):
                    errors.append("unknown")
                else:
                    events.append(body)
                frame = ""
            elif len(frame) >= 13:  # marker + length + at most nine letters + sum
                errors.append("oversize")
                frame = ""
            else:
                frame += char
    if frame:
        errors.append("truncated")
    if not events and not errors:
        errors.append("empty")
    return events, errors


def main(path):
    with open(path, encoding="ascii", newline="") as file:
        chunks = [row["chunk"] for row in csv.DictReader(file)]
    events, errors = parse(chunks)
    if any(parse(parts) != (events, errors)
           for parts in (["".join(chunks)], list("".join(chunks)))):
        errors.append("chunk-dependent")
    print(f"reads={len(chunks)} accepted={','.join(events) or '-'}")
    print("FAIL " + ",".join(errors) if errors else "PASS same order")
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
