import json
import unittest
from pathlib import Path

from src.placement import audit


def fixture(name):
    return json.loads(Path(f"fixtures/{name}.json").read_text())


class Placement(unittest.TestCase):
    def setUp(self):
        self.case = fixture("sample")

    def test_sample(self):
        self.assertEqual(audit(self.case), "selected=mixed loop@ram pc=126")

    def test_entry(self):
        self.case["claim"].update(section="entry", memory="flash", pc=802)
        self.assertIn("entry@flash", audit(self.case))

    def test_overclaim(self):
        for name, message in [("inactive", "selected=mixed"), ("whole", "whole-image")]:
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, message):
                audit(fixture(name))

    def test_order(self):
        events = self.case["events"]
        events[1], events[2] = events[2], events[1]
        with self.assertRaisesRegex(ValueError, "before copy"):
            audit(self.case)

    def test_copy_endpoints(self):
        for field in ("source", "destination"):
            case = fixture("sample")
            case["events"][1][field] += 1
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, "misdirected"):
                audit(case)

    def test_wrong_region(self):
        self.case["claim"]["memory"] = "flash"
        with self.assertRaisesRegex(ValueError, "no matching"):
            audit(self.case)

    def test_short_copy(self):
        self.case["events"][1]["length"] -= 1
        with self.assertRaisesRegex(ValueError, "incomplete"):
            audit(self.case)

    def test_exclusive_end_and_load_address(self):
        for pc in (132, 846):
            self.case["events"][-1]["pc"] = pc
            with self.subTest(pc=pc), self.assertRaisesRegex(ValueError, "0 run ranges"):
                audit(self.case)

    def test_ambiguous_map(self):
        self.case["maps"]["mixed"]["helper"]["run"] = 125
        with self.assertRaisesRegex(ValueError, "2 run ranges"):
            audit(self.case)

    def test_unsampled_address(self):
        self.case["claim"]["pc"] = 125
        with self.assertRaisesRegex(ValueError, "no matching"):
            audit(self.case)
