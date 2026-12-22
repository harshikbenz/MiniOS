import itertools
import unittest
from pager import simulate


class PagerTests(unittest.TestCase):
    def test_worked_example(self):
        for policy, expected in (("fifo", 5), ("lru", 4), ("opt", 4)):
            self.assertEqual(simulate("ABACAB", 2, policy), (6 - expected, expected))
            self.assertEqual(simulate([], 2, policy), (0, 0))
            self.assertEqual(simulate("ABACAB", 3, policy), (3, 3))

    def test_bad_arguments(self):
        for n, policy in [(0, "lru"), (-1, "opt"), (4, "unknown")]:
            with self.assertRaises(ValueError):
                simulate("AB", n, policy)

    def test_fifo_anomaly(self):
        trace = "123412512345"
        self.assertEqual([simulate(trace, n, "fifo")[1] for n in (3, 4)], [9, 10])

    def test_optimal_against_exhaustive_search(self):
        def best(pages, frames):
            if not pages:
                return 0
            page, rest = pages[0], pages[1:]
            if page in frames:
                return best(rest, frames)
            if len(frames) < 2:
                return 1 + best(rest, frames | {page})
            return 1 + min(best(rest, frames - {v} | {page}) for v in frames)

        for trace in itertools.product("ABC", repeat=6):
            self.assertEqual(simulate(trace, 2, "opt")[1], best(trace, set()))


if __name__ == "__main__":
    unittest.main()
