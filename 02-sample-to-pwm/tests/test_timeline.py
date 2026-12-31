import unittest

from src.timeline import inspect


class TimelineTests(unittest.TestCase):
    def events(self, read, write):
        return [("edge", 36), ("trigger", 4), ("hold", 8), ("load", 30),
                ("entry", 10), ("ready", 14), ("write", write), ("read", read)]

    def test_order_independent(self):
        rows = self.events(15, 24)
        self.assertEqual(inspect(rows), inspect(reversed(rows)))
        self.assertEqual(inspect(rows)[1:], (1, 6, []))

    def test_read_at_ready(self):
        self.assertEqual(inspect(self.events(14, 29))[3], [])

    def test_read_before_ready(self):
        self.assertEqual(inspect(self.events(13, 24))[3], ["early read"])

    def test_write_at_load(self):
        self.assertEqual(inspect(self.events(15, 30))[3], ["missed deadline"])

    def test_two_failures(self):
        self.assertEqual(inspect(self.events(12, 31))[3], ["early read", "missed deadline"])

    def test_duplicate(self):
        with self.assertRaises(ValueError):
            inspect(self.events(15, 24) + [("entry", 11)])
