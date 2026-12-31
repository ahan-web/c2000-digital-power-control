import csv
import unittest

from src.slot import replay


def read(name):
    with open(f"fixtures/{name}.csv", newline="") as file:
        rows = csv.reader(file)
        next(rows)
        return list(rows)


class SlotTests(unittest.TestCase):
    def test_no_overwrite(self):
        log, error = replay(read("burst"))
        self.assertFalse(error)
        self.assertEqual(log, ["publish 1.A", "busy 1.B", "copy 1.A",
                               "release 1.A", "publish 1.B", "copy 1.B", "release 1.B"])

    def test_deadline(self):
        rows = read("late")
        self.assertEqual(replay(rows)[1], "late ACK 1.A age=4")
        rows[-1][0] = "3"
        self.assertFalse(replay(rows)[1])

    def test_polling(self):
        log, error = replay(read("spin") + [(2, "offer", "1.B")])
        self.assertIn("exhausted", error)
        self.assertNotIn("publish 1.B", log)

    def test_epoch(self):
        rows = read("reset")
        self.assertEqual(replay(rows)[1], "stale ACK 1.B slot=2.B")
        rows[-1][-1] = "2.B"
        self.assertFalse(replay(rows)[1])

    def test_early_ack(self):
        self.assertIn("early", replay([(0, "offer", "1.A"), (1, "ack", "1.A")])[1])

    def test_retry_required(self):
        self.assertIn("unfinished", replay(read("burst")[:5])[1])

    def test_duplicate(self):
        self.assertIn("invalid", replay(read("burst") + [(6, "offer", "1.B")])[1])

    def test_empty(self):
        self.assertTrue(replay([])[1])

    def test_deadline_before_ack(self):
        self.assertIn("deadline", replay([(0, "offer", "1.A"), (4, "poll", "1.A")])[1])

    def test_duplicate_copy(self):
        rows = read("burst")
        rows.insert(4, rows[3])
        self.assertIn("unexpected copy", replay(rows)[1])

    def test_bad_tag(self):
        for tag in ("1", "1.", "1.A.B"):
            self.assertIn("invalid", replay([(0, "offer", tag)])[1])
