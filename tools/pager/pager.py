"""Offline page-reference experiments. Tokens are page IDs, not byte addresses."""
import argparse
from collections import OrderedDict, defaultdict, deque


def simulate(trace, capacity, policy):
    if capacity < 1 or policy not in ("fifo", "lru", "opt"):
        raise ValueError("expected positive capacity and fifo, lru or opt")
    pages = list(trace)
    future = defaultdict(deque)
    if policy == "opt":
        for i, page in enumerate(pages):
            future[page].append(i)

    def next_use(page):
        return future[page][0] if future[page] else len(pages)

    frames = OrderedDict()
    misses = 0
    for page in pages:
        if policy == "opt":
            future[page].popleft()
        if page in frames:
            if policy == "lru":
                frames.move_to_end(page)
            continue
        misses += 1
        if len(frames) == capacity:
            if policy == "opt":
                del frames[max(frames, key=next_use)]
            else:
                frames.popitem(last=False)
        frames[page] = None
    return len(pages) - misses, misses


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pages", nargs="*")
    parser.add_argument("--frames", type=int, nargs="+", default=[1, 2, 3])
    args = parser.parse_args()
    if min(args.frames) <= 0:
        parser.error("frame capacities must be positive")
    print("frames policy hits misses")
    for size in args.frames:
        for name in ("fifo", "lru", "opt"):
            print(size, name, *simulate(args.pages, size, name))
