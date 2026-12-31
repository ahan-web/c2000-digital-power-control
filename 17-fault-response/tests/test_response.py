from pathlib import Path
import unittest

from src.response import read, replay


def trace(name="sequence"):
    return read(Path(__file__).resolve().parents[1] / "fixtures" / (name + ".csv"))


class ResponseTests(unittest.TestCase):
    def test_two_episodes(self):
        self.assertEqual(replay(trace()), (True, "ticks=14 first=current@5,silence@13 end=locked"))

    def test_negative_traces(self):
        for name, reason in [("permit", "tick=5 permit"), ("overwrite", "tick=7 cause"),
                             ("restart", "tick=8 cause")]:
            with self.subTest(name=name):
                ok, detail = replay(trace(name))
                self.assertFalse(ok)
                self.assertIn(reason, detail)

    def test_priority_on_tie(self):
        rows = trace()
        rows[-1].update(oc="1", cause="current")
        self.assertTrue(replay(rows)[0])

    def test_deadline_heartbeat_wins(self):
        rows = trace()
        rows[-1].update(beat="1", cause="-", phase="run", permit="1")
        self.assertTrue(replay(rows)[0])

    def test_reset_does_not_start(self):
        rows = trace()
        rows[9]["permit"] = "1"
        self.assertIn("tick=9 permit", replay(rows)[1])

    def test_resume_is_not_start(self):
        rows = trace()
        rows[4]["request"] = "resume"
        self.assertIn("tick=4 phase", replay(rows)[1])

    def test_missing_tick(self):
        rows = trace()
        del rows[2]
        with self.assertRaises(ValueError):
            replay(rows)

    def test_no_initial_heartbeat(self):
        rows = trace()[:1]
        rows[0].update(beat="0", cause="silence", phase="locked", permit="0")
        self.assertEqual(replay(rows), (True, "ticks=1 first=silence@0 end=locked"))

    def test_reset_outside_lock(self):
        rows = trace()
        rows[11]["request"] = "reset"
        self.assertTrue(replay(rows)[0])

    def test_empty_window(self):
        with self.assertRaises(ValueError):
            replay([])
