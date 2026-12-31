import unittest
from src.voltage import observe


class VoltageTests(unittest.TestCase):
    def test_common_shift(self):
        self.assertEqual(observe(5200, 1200, 0), (3200, 4000, "agree"))
        self.assertEqual(observe(7400, 3400, 0), (5400, 4000, "agree"))

    def test_crossing(self):
        self.assertEqual(observe(7700, 3600, 2000, 0.06), (5710, 4220, "early-CV"))
        self.assertEqual(observe(7700, 3600, 2000, 0.05)[2], "early-CV")
        self.assertEqual(observe(7700, 3600, 2000, 0.049)[2], "agree")
        self.assertEqual(observe(7800, 3600, -1000, 0.05)[2], "late-CV")

    def test_limits(self):
        for p, m, reason in [(8100, 4100, "tap-range"), (7900, 4300, "common-range"),
                             (7000, 1500, "output-range"), (7100, 2000, "adc-range")]:
            self.assertEqual(observe(p, m, 0)[1:], (None, reason))

    def test_valid_accuracy_is_separate(self):
        self.assertEqual(observe(5200, 1200, 1000, 0.06)[1:], (4060, "agree"))

    def test_inclusive_windows(self):
        for p, m in [(2000, 0), (8000, 4000), (1200, 1800), (6000, 1000)]:
            self.assertEqual(observe(p, m, 0)[2], "agree")
        self.assertEqual(observe(6200, 1000, 0)[2], "adc-range")

    def test_first_failure_survives_recovery(self):
        from pathlib import Path
        import subprocess
        import sys
        program = Path(__file__).parents[1] / "src/voltage.py"
        for case, first in [("clean", "none"), ("lead", "2"), ("lift", "1")]:
            run = subprocess.run([sys.executable, "-B", program, case],
                                 capture_output=True, text=True)
            self.assertEqual(run.returncode, int(first != "none"))
            self.assertEqual(run.stdout.splitlines()[-1], "first_failure=" + first)
