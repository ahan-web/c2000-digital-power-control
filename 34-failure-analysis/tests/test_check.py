import csv
import unittest
from pathlib import Path

from src.check import check


def read(name="normal"):
    with (Path("fixtures") / (name + ".csv")).open(newline="") as stream:
        return list(csv.DictReader(stream))


class TestEvidence(unittest.TestCase):
    def test_normal(self):
        self.assertEqual(check(read()), [])


    def test_different_precursors(self):
        from src.check import first
        rows = read()
        self.assertEqual(first(rows[:4]), ("I@2", None))
        self.assertEqual(first(rows[4:]), ("V@1", None))

    def test_reject_bad_evidence(self):
        for name, reason in (("gap", "gap"), ("clipped", "range"),
                             ("clock", "alignment"), ("screen", "display")):
            with self.subTest(name=name):
                self.assertIn(reason, check(read(name))[0])

    def test_coincident_negative_current(self):
        from src.check import first
        rows = read()[4:]
        rows[1]["current"] = "-6"
        self.assertEqual(first(rows), ("I+V@1", None))

    def test_no_violation(self):
        from src.check import first
        rows = read()[:4]
        for row in rows:
            row.update(current="5", voltage="7")
        self.assertEqual(first(rows), ("none in window", None))

    def test_screen_rejects_both(self):
        self.assertEqual(check(read("screen")),
                         ["A display-only evidence", "B display-only evidence"])

    def test_invalid_tail_after_first_violation(self):
        for key in ("current", "voltage", "command", "applied", "final", "gate"):
            rows = read()
            rows[3][key] = ""
            self.assertTrue(check(rows), key)

    def test_first_row_already_high(self):
        from src.check import first
        rows = read()[:4]
        rows[0]["voltage"] = "9"
        self.assertEqual(first(rows), ("V@0", None))

    def test_duplicate_or_reordered(self):
        for slot in ("1", "3"):
            rows = read()
            rows[2]["slot"] = slot
            self.assertIn("reorder", check(rows)[0])

    def test_early_marker(self):
        rows = read()
        rows[1]["final"] = "STOP"
        self.assertIn("terminal", check(rows)[0])

    def test_other_window_still_valid(self):
        from src.check import first
        self.assertEqual(first(read("gap")[-4:]), ("V@1", None))

    def test_truncated_tail(self):
        self.assertIn("terminal", check(read()[:-1])[0])
