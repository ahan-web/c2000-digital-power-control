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


    def test_invalid_bit(self):
        rows = read()
        rows[2]["event"] = "2"
        self.assertIn("invalid", check(rows)[0])

    def test_refresh_phase(self):
        from contextlib import redirect_stdout
        from io import StringIO

        rows = read()
        for phase, expected in ((0, "[2]"), (2, "[]")):
            for row in rows:
                row["display"] = str(int(int(row["slot"]) % 4 == phase))
            with redirect_stdout(StringIO()) as output:
                self.assertEqual(check(rows), [])
            self.assertIn(f"unseen={expected} split=4,5", output.getvalue())

    def test_quiet(self):
        self.assertIn("quiet", check(read("quiet"))[0])

    def test_different_slots_even_with_same_foreground(self):
        self.assertIn("common", check(read("mixed"))[0])

    def test_fully_frozen(self):
        rows = read("frozen")
        for row in rows[4:6]:
            row.update(serial="33", pwm="43")
        self.assertEqual(check(rows), [])

    def test_unique_pair_required(self):
        for index in (3, 4):
            rows = read()
            rows[index]["read_a"] = "0" if index == 3 else "1"
            self.assertIn("common", check(rows)[0])

    def test_partial_pause(self):
        self.assertIn("advanced", check(read("frozen"))[0])

    def test_actual_quiet(self):
        rows = read("quiet")
        rows[2]["event"] = "0"
        self.assertEqual(check(rows), [])

    def test_missing_slot(self):
        rows = read()
        del rows[3]
        self.assertIn("incomplete", check(rows)[0])
