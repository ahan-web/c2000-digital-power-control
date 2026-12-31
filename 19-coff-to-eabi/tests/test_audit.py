import csv
import unittest
from pathlib import Path

from src.audit import audit


def load(name):
    with (Path(__file__).resolve().parents[1] / "fixtures" / name).open() as stream:
        return list(csv.DictReader(stream))


class AuditTests(unittest.TestCase):
    def setUp(self):
        self.rows = load("clean.csv")

    def test_runtime_spelling_preserved(self):
        self.assertEqual(audit(self.rows), [])

    def test_three_independent_findings(self):
        self.assertCountEqual(audit(load("mixed.csv")), [
            "CPU1 math:offset abi=COFF",
            "CPU2 runtime:init unresolved=_serve",
            "CPU2 buffer unplaced=.bss",
        ])

    def test_repair_only_the_reference(self):
        rows = load("mixed.csv")
        for row in rows:
            if row["needs"] == "_serve":
                row["needs"] = "serve"
        self.assertEqual(audit(rows), [
            "CPU1 math:offset abi=COFF", "CPU2 buffer unplaced=.bss"])

    def test_runtime_is_checked_too(self):
        self.rows[1]["abi"] = "COFF"
        self.assertEqual(audit(self.rows), ["CPU1 runtime:init abi=COFF"])

    def test_no_cross_core_resolution(self):
        self.rows[0]["needs"] = "serve"
        self.assertIn("CPU1 vector unresolved=serve", audit(self.rows))

    def test_missing_entry_and_runtime(self):
        self.assertIn("CPU1 entry count=0", audit(self.rows[1:]))
        self.rows[1]["role"] = "object"
        self.assertIn("CPU1 rts count=0", audit(self.rows))

    def test_duplicate_in_same_image(self):
        self.rows.append(self.rows[-1])
        self.assertIn("CPU2 duplicate queue", audit(self.rows))
