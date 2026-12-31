"""Check two synthetic C28x link inventories against an EABI migration policy."""
import csv
import sys
from collections import Counter


def audit(rows):
    issues = []
    for core in ("CPU1", "CPU2"):
        group = [row for row in rows if row["core"] == core]
        roles = Counter(row["role"] for row in group)
        for role in ("entry", "rts"):
            if roles[role] != 1:
                issues.append(f"{core} {role} count={roles[role]}")
        definitions = Counter(row["defines"] for row in group)
        for symbol, count in definitions.items():
            if count > 1:
                issues.append(f"{core} duplicate {symbol}")
        for row in group:
            tag = f'{core} {row["unit"]}'
            if row["abi"] != "EABI":
                issues.append(f'{tag} abi={row["abi"]}')
            for symbol in row["needs"].split():
                if symbol not in definitions:
                    issues.append(f"{tag} unresolved={symbol}")
            if not row["region"].strip():
                issues.append(f'{tag} unplaced={row["section"]}')
    for row in rows:
        if row["core"] not in ("CPU1", "CPU2"):
            issues.append(f'unknown core={row["core"]}')
    return issues


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8") as stream:
        findings = audit(list(csv.DictReader(stream)))
    print("\n".join(findings) or "PASS CPU1 CPU2 EABI inventories")
    sys.exit(int(bool(findings)))
