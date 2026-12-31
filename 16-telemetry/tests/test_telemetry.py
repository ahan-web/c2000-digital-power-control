from pathlib import Path
import unittest

from src.telemetry import audit, read


def trace(name):
    return read(Path(__file__).resolve().parents[1] / "fixtures" / (name + ".csv"))


class TelemetryTests(unittest.TestCase):
    def test_signed_area(self):
        text, errors = audit(trace("square"))
        self.assertEqual(errors, [])
        self.assertIn("full=4C,32J", text)

    def test_smoothing(self):
        text, errors = audit(trace("smooth"))
        self.assertEqual(errors, ["hidden-error"])
        self.assertIn("peak_A=1/0.250", text)

    def test_lost_flat_sample(self):
        text, errors = audit(trace("gap"))
        self.assertEqual(errors, ["fixed-bias"])
        self.assertIn("hold=4C,32J fixed=1C,8J", text)

    def test_missing_edge(self):
        rows = trace("square")
        rows[2]["sent"] = 0
        text, errors = audit(rows)
        self.assertEqual(errors, ["hold-bias", "fixed-bias"])
        self.assertIn("hold=8C,64J", text)

    def test_power_changes_without_charge_error(self):
        rows = trace("gap")
        rows[1]["voltage_V"] = 9
        text, errors = audit(rows)
        self.assertIn("full=4C,35J", text)
        self.assertIn("hold-bias", errors)

    def test_visible_excursion(self):
        rows = trace("square")
        rows[0]["feedback_A"] = 5
        self.assertEqual(audit(rows)[1], ["tracking-error"])

    def test_bad_time_and_missing_seed(self):
        for key in ("end_s", "sent"):
            rows = trace("square")
            rows[0][key] = 0
            with self.assertRaises(ValueError):
                audit(rows)

    def test_exact_comparison_before_rounding(self):
        rows = [dict(start_s=i, end_s=i+1, target_A=0, feedback_A=value,
                     voltage_V=8, sent=1)
                for i, value in enumerate([1, -1, 0, -1, 0, 1, 0, 1])]
        text, errors = audit(rows)
        self.assertIn("peak_A=1/0.300", text)
        self.assertEqual(errors, ["tracking-error"])

    def test_loss_can_leave_both_totals_intact(self):
        rows = trace("gap")
        rows[0]["target_A"] = rows[0]["feedback_A"] = 0
        rows[1]["target_A"] = rows[1]["feedback_A"] = 0
        self.assertEqual(audit(rows)[1], [])
