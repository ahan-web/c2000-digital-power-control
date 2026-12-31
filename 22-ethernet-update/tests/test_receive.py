import csv
import subprocess
import sys
import unittest
from itertools import permutations
from pathlib import Path

from src.receive import receive


def rows(name):
    with (Path(__file__).resolve().parents[1] / "fixtures" / name).open() as stream:
        return list(csv.DictReader(stream))


class ReceiveTests(unittest.TestCase):
    def setUp(self):
        self.data = bytes.fromhex("1021324354657687")

    def test_cli_with_reference_file(self):
        root = Path(__file__).resolve().parents[1]
        [spec] = rows("reference.csv")
        self.assertEqual(spec["target"], "CPU2")
        self.assertEqual(bytes.fromhex(spec["hex"]), self.data)
        for name, status in [("arrivals", 0), ("gap", 1), ("wrong", 1),
                             ("conflict", 1), ("corrupt", 1)]:
            with self.subTest(name=name):
                result = subprocess.run([
                    sys.executable, "-B", "src/receive.py",
                    "fixtures/reference.csv", f"fixtures/{name}.csv"],
                    cwd=root, text=True, capture_output=True)
                self.assertEqual(result.returncode, status, result.stderr)
                self.assertEqual(result.stdout.strip(),
                                 receive(spec["target"], self.data, rows(name + ".csv")))

    def test_all_permutations(self):
        for sequence in permutations(rows("arrivals.csv")):
            self.assertEqual(receive("CPU2", self.data, sequence),
                             "CANDIDATE target=CPU2 unique=8 received=10 writes=0")

    def test_sum_equals_length_but_gap(self):
        self.assertEqual(receive("CPU2", self.data, rows("gap.csv")),
                         "REJECT gap at=2 unique=6 received=8")

    def test_late_conflict(self):
        self.assertEqual(receive("CPU2", self.data, rows("conflict.csv")),
                         "REJECT conflict at=3")

    def test_target(self):
        data = rows("wrong.csv")
        self.assertEqual(receive("CPU2", self.data, data),
                         "REJECT target=CPU1 expected=CPU2")
        self.assertTrue(receive("CPU1", self.data, data).startswith("CANDIDATE"))

    def test_complete_but_changed(self):
        self.assertEqual(receive("CPU2", self.data, rows("corrupt.csv")),
                         "REJECT content at=7")

    def test_bounds(self):
        for offset, payload in [(-1, "10"), (7, "8700"), (0, "")]:
            row = dict(target="CPU2", offset=offset, hex=payload)
            self.assertIn("REJECT range", receive("CPU2", self.data, [row]))

    def test_no_input(self):
        self.assertIn("REJECT gap", receive("CPU2", self.data, []))
        self.assertIn("REJECT empty", receive("CPU2", b"", []))
