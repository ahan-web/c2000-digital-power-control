"""Audit one claim against one synthetic CPU image. All addresses are toy slots."""
import json
import sys
from pathlib import Path


def audit(case):
    build = case["selected"]
    claim = case["claim"]
    if claim["build"] != build:
        raise ValueError(f"selected={build} claimed={claim['build']}")
    sections = case["maps"][build]
    if claim["section"] == "*":
        raise ValueError("samples cannot establish whole-image execution")
    seen = []
    copied = set()
    for event in case["events"]:
        if "copy" in event:
            name = event["copy"]
            section = sections[name]
            if (event["source"], event["destination"], event["length"]) != (
                section["load"], section["run"], section["length"]
            ):
                raise ValueError(f"incomplete or misdirected copy of {name}")
            copied.add(name)
            continue
        pc = event["pc"]
        matches = [name for name, s in sections.items()
                   if s["run"] <= pc < s["run"] + s["length"]]
        if len(matches) != 1:
            raise ValueError(f"pc={pc} has {len(matches)} run ranges")
        name = matches[0]
        section = sections[name]
        if section["load"] != section["run"] and name not in copied:
            raise ValueError(f"pc={pc} before copy of {name}")
        seen.append((name, section["memory"], pc))
    wanted = (claim["section"], claim["memory"], claim["pc"])
    if wanted not in seen:
        raise ValueError("no matching sample for claim")
    return f"selected={build} {wanted[0]}@{wanted[1]} pc={wanted[2]}"


if __name__ == "__main__":
    try:
        print("PASS", audit(json.loads(Path(sys.argv[1]).read_text())))
    except ValueError as error:
        print("FAIL", error)
        sys.exit(1)
