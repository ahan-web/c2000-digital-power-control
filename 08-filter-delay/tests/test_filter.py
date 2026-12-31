import csv
import unittest

from src.filter import replay


class Selection(unittest.TestCase):
    def setUp(self):
        with open("fixtures/step.csv", newline="") as stream:
            self.rows = list(csv.DictReader(stream))
        self.run_data = list(replay(self.rows))

    def test_oracle(self):
        for row, point in zip(self.rows, self.run_data):
            self.assertAlmostEqual(float(row["expected_A"]), point[3])

    def test_report_after_read(self):
        self.assertEqual(self.run_data[3][1:5], (1, 4.5, 4, 0.25))
        self.assertEqual(self.run_data[4][1:5], (2, 5.75, 5.75, 0.5))

    def test_report_removed(self):
        self.rows[3]["report_after"] = "0"
        self.assertAlmostEqual(list(replay(self.rows))[4][3], 19 / 3)

    def test_gain_alone(self):
        fixed = list(replay(self.rows, fixed_gain=True))
        self.assertEqual([p[3] for p in fixed], [p[3] for p in self.run_data])
        self.assertNotEqual(fixed[-1][-1], self.run_data[-1][-1])

    def test_cascade(self):
        alt = list(replay(self.rows, cascade=True))
        self.assertEqual(next(i for i, p in enumerate(alt) if p[3] >= 3), 4)
        self.assertEqual(alt[2][3], 1)
        self.assertEqual(alt[4][3], self.run_data[4][3])

    def test_published_totals_and_verdicts(self):
        import subprocess
        import sys

        for flags, total, status in [
            ([], "5.171875", 0),
            (["--fixed-gain"], "4.8359375", 0),
            (["--cascade"], "5.796875", 1),
        ]:
            with self.subTest(flags=flags):
                result = subprocess.run(
                    [sys.executable, "-B", "src/filter.py", "fixtures/step.csv", *flags],
                    capture_output=True, text=True,
                )
                self.assertEqual(result.returncode, status)
                self.assertIn(f"sum={total}\n", result.stdout)
                if status:
                    self.assertIn("FAIL n=2 expected=2 got=1 A", result.stdout)
                else:
                    self.assertIn("PASS", result.stdout)
