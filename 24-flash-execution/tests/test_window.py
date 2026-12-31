import json
import unittest
from pathlib import Path

from src.window import audit


def fixture(name):
    return json.loads(Path(f"fixtures/{name}.json").read_text())


class Window(unittest.TestCase):
    def setUp(self):
        self.case = fixture("clear")

    def test_boundaries(self):
        self.assertIn("busy=[3,9)", audit(self.case))
        self.case["reads"].append([3, "vector", "A"])
        with self.assertRaisesRegex(ValueError, "vector reads"):
            audit(self.case)

    def test_defects(self):
        for name, message in [("constant", "table reads"), ("owners", "pump"),
                              ("early", "require issue"), ("mismatch", "expected=81")]:
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, message):
                audit(fixture(name))

    def test_writer(self):
        self.case.update(writer="CPU2", pump=["CPU2"])
        with self.assertRaisesRegex(ValueError, "wrong bank"):
            audit(self.case)
        self.case["target"] = "B"
        self.case["reads"] = [[t, r, "B" if m == "A" else m]
                              for t, r, m in self.case["reads"]]
        self.assertIn("CPU2 bank=B", audit(self.case))

    def test_failed_checks(self):
        for flag in ("issued", "status_ok", "clock_checked", "ecc_checked"):
            with self.subTest(flag=flag), self.assertRaises(ValueError):
                audit(dict(self.case, **{flag: False}))

    def test_range(self):
        for change in (dict(count32=1), dict(readback=[37]), dict(readback=[37, -1])):
            with self.subTest(change=change), self.assertRaises(ValueError):
                audit(dict(self.case, **change))

    def test_missing_role(self):
        for role in ("api", "caller", "wait"):
            reads = [row for row in self.case["reads"] if row[1] != role]
            with self.subTest(role=role), self.assertRaisesRegex(ValueError, "missing writer"):
                audit(dict(self.case, reads=reads))

    def test_unmodeled_region(self):
        self.case["reads"].append([7, "message", "rom"])
        with self.assertRaisesRegex(ValueError, "outside modeled RAM"):
            audit(self.case)

    def test_empty_path(self):
        with self.assertRaisesRegex(ValueError, "missing writer"):
            audit(dict(self.case, reads=[]))
