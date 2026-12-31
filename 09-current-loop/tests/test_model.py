import csv
import math
import unittest

from src.model import margins, plant, replay, response


class CurrentLoop(unittest.TestCase):
    def setUp(self):
        with open("fixtures/step.csv", newline="") as stream:
            self.rows = list(csv.reader(stream))[1:]

    def test_step_and_release(self):
        trace = list(replay(self.rows))
        self.assertEqual([row[1] for row in trace], [1, 1.5, 4, 5.5, 2.75, 1.375, 1.375])
        self.assertEqual([row[2:4] for row in trace[:2]], [(-1, 0), (-1, 1)])
        self.assertEqual(trace[2][4:7], (7, 5, 0.7))
        self.assertLess(trace[5][6], 0.7)

    def test_first_damage_after_saturation(self):
        bad = list(replay(self.rows, True))
        self.assertEqual(next(k for k, x, *_, expected in bad if x != expected), 3)
        self.assertEqual(bad[3][1], 7.5)

    def test_lower_clamp(self):
        rows = [(-21, 1, 4, -10), (1, 1, 4, -9)]
        self.assertEqual(list(replay(rows))[1][1], -9)

    def test_only_duty_clips(self):
        first, second = replay([(2.8, 1, 4, 1.9), (1, 1, 4, 1.9)])
        self.assertAlmostEqual(first[4], 4.9)
        self.assertEqual(first[4], first[5])
        self.assertEqual(first[6], 0.7)
        self.assertAlmostEqual(second[1], 1.9)

    def test_linear_experiment(self):
        self.assertEqual([round(v, 5) for v in plant(False)],
                         [0.2, 0.44, 0.648, 0.8016, 0.90272])
        self.assertEqual([round(v, 5) for v in plant(True)],
                         [0.6, 0.92, 1.064, 1.1088, 1.10496])
        f, pm, delayed = margins()
        self.assertAlmostEqual(abs(response(2 * math.pi * f)), 1)
        self.assertAlmostEqual(pm - delayed, 360 * f)
        self.assertAlmostEqual(pm - delayed, 35.96137, places=5)
        self.assertGreater(pm, 45)
        self.assertLess(delayed, 45)
