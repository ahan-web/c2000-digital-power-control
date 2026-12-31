from pathlib import Path
import unittest

from src.cycle import read, reconstruct


def trace(name="normal"):
    return read(Path(__file__).resolve().parents[1] / "fixtures" / (name + ".csv"))


class CycleTests(unittest.TestCase):
    def test_normal_in_reverse_file_order(self):
        self.assertEqual(reconstruct(trace()[::-1]),
                         (True, "PASS channel=L generation=B age=1 slack=2 active=13 feedback=1A"))

    def test_first_boundary(self):
        for name, reason in [("old", "4 reason=adopt-generation,adopt-target"),
                             ("stale", "6 reason=stale-sample"),
                             ("late", "10 reason=load-generation,deadline,active-compare"),
                             ("combined", "4 reason=adopt-generation,adopt-target")]:
            with self.subTest(name=name):
                ok, detail = reconstruct(trace(name))
                self.assertFalse(ok)
                self.assertIn("first=" + reason, detail)

    def test_ambiguous_trace(self):
        for rows in (trace("missing"), trace()[:-1], trace() + trace()):
            self.assertTrue(reconstruct(rows)[1].startswith("UNKNOWN"))

    def test_age_and_write_boundaries(self):
        rows = trace()
        rows[3]["tick"] = "4"
        self.assertTrue(reconstruct(rows)[0])
        rows[8]["tick"] = "10"
        self.assertIn("reason=deadline", reconstruct(rows)[1])

    def test_isolated_mutations(self):
        for index, key, value, reason in [(2, "channel", "R", "adopt-channel"),
                                          (5, "value", "1", "fault-in-run"),
                                          (6, "value", "3", "arithmetic"),
                                          (7, "value", "4", "reason=limit"),
                                          (8, "value", "12", "reason=compare"),
                                          (10, "value", "3", "report-feedback"),
                                          (3, "tick", "9", "inconsistent-clock")]:
            with self.subTest(reason=reason):
                rows = trace()
                rows[index][key] = value
                self.assertIn(reason, reconstruct(rows)[1])

    def test_discharge(self):
        rows = trace()
        for row, value in zip(rows, [-3, -3, -3, -1, -3, 0, -4, -3, 7, 7, -1]):
            row["value"] = str(value)
        self.assertTrue(reconstruct(rows)[0])

    def test_matching_wrong_write_and_load(self):
        rows = trace("late")
        rows[8]["value"] = "12"
        rows[9]["generation"] = "B"
        self.assertEqual(reconstruct(rows),
                         (False, "FAIL first=10 reason=deadline,active-compare age=1 slack=-1"))

    def test_matching_value_does_not_excuse_late_write(self):
        rows = trace()
        rows[8]["tick"] = "11"
        self.assertEqual(reconstruct(rows),
                         (False, "FAIL first=10 reason=deadline age=1 slack=-1"))

    def test_same_tick_and_just_outside_age(self):
        rows = trace()
        rows[3]["tick"] = "6"
        rows[8]["tick"] = "9"
        self.assertTrue(reconstruct(rows)[0])
        rows[3]["tick"] = "3"
        self.assertEqual(reconstruct(rows),
                         (False, "FAIL first=6 reason=stale-sample age=3 slack=1"))

    def test_invalid_generation_placeholder(self):
        for index, generation in [(0, "-"), (3, "B"), (5, "B")]:
            rows = trace()
            rows[index]["generation"] = generation
            self.assertIn("UNKNOWN invalid-generation", reconstruct(rows)[1])

    def test_report_must_follow_write(self):
        rows = trace("late")
        rows[-1]["tick"] = rows[8]["tick"]
        self.assertEqual(reconstruct(rows), (False, "UNKNOWN inconsistent-clock"))
