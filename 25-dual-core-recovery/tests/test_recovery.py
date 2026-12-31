import json
import unittest
from pathlib import Path

from src.recovery import audit, snapshots


def fixture(name):
    return json.loads(Path(f"fixtures/{name}.json").read_text())


class Recovery(unittest.TestCase):
    def setUp(self):
        self.case = fixture("cuts")

    def test_all_boundaries(self):
        self.assertEqual(list(snapshots(self.case)), ["empty"] * 8 + ["partial", "sealed"])
        self.assertEqual(audit(self.case).split(), ["0=J+K", "1=J+K", "2=J+K", "3=J+K",
                        "4=J+K", "5=J+K", "6=WAIT", "7=J+K", "8=J+K", "9=M+N"])

    def test_unsupported_claims(self):
        for name, cut in [("half", 2), ("torn", 8), ("silent", 6)]:
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, f"cut={cut} "):
                audit(fixture(name))

    def test_no_spare(self):
        self.case.update(previous=None, claims=["WAIT"] * 9 + ["M+N"])
        self.assertIn("8=WAIT", audit(self.case))

    def test_incomplete_pair(self):
        for field in ("previous", "candidate"):
            case = fixture("cuts")
            case[field].pop()
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, "two image"):
                audit(case)

    def test_one_reply_after_seal(self):
        self.case["restart"]["9"].pop()
        with self.assertRaisesRegex(ValueError, "cut=9 record=sealed expected=WAIT"):
            audit(self.case)
        self.case["claims"][9] = "WAIT"
        self.assertIn("9=WAIT", audit(self.case))

    def test_stale_identity_after_commit(self):
        self.case["restart"]["9"] = ["J", "K"]
        with self.assertRaisesRegex(ValueError, "cut=9 record=sealed expected=WAIT"):
            audit(self.case)

    def test_compatibility(self):
        self.case["allowed"].pop()
        with self.assertRaisesRegex(ValueError, "compatible"):
            audit(self.case)

    def test_failed_verification(self):
        self.case["checks"][1] = False
        with self.assertRaisesRegex(ValueError, "CPU2"):
            audit(self.case)

    def test_replacement_invalidates_check(self):
        self.case["events"].insert(4, "receive1")
        with self.assertRaisesRegex(ValueError, "verified"):
            audit(self.case)

    def test_missing_ready_or_record(self):
        for event in ("ready1", "ready2", "begin"):
            case = fixture("cuts")
            case["events"].remove(event)
            with self.subTest(event=event), self.assertRaisesRegex(ValueError, "transition"):
                audit(case)
