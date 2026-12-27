"""Rebuild or verify the offline demo. Uses only Python's standard library."""

import argparse
from itertools import combinations, permutations
from pathlib import Path
from random import Random

OUTPUT = Path(__file__).resolve().parents[1] / "assets" / "levels.txt"


def lines(n):
    return [[r * n + c for c in range(n)] for r in range(n)] + [
        list(range(c, n * n, n)) for c in range(n)
    ]


def blocks(n):
    return [[i, i + 1, i + n, i + n + 1] for i in range(n * n - n) if i % n < n - 1]


def neighbors(n, i):
    for j in (i - 1, i + 1, i - n, i + n):
        if 0 <= j < n * n and abs(j % n - i % n) + abs(j // n - i // n) == 1:
            yield j


def forecast(n, board, edges):
    """Build a proof using only local saturation, squares and paired tiles."""
    b = list(board)
    proof = []
    groups, squares = lines(n), blocks(n)
    while 0 in b:
        for k, group in enumerate(groups + squares):
            empty = [i for i in group if b[i] == 0]
            if not empty:
                continue
            limit = n // 2 if k < 2 * n else 3
            for token in (1, 2):
                if sum(b[i] == token for i in group) == limit:
                    target = empty[0]
                    b[target] = 3 - token
                    proof.append((target, 1 if k < n else 2 if k < 2 * n else 3))
                    break
            else:
                continue
            break
        else:
            for a, c, equal in edges:
                if bool(b[a]) != bool(b[c]):
                    if b[c]:
                        a, c = c, a
                    b[c] = b[a] if equal else 3 - b[a]
                    proof.append((c, 4 if equal else 5))
                    break
            else:
                return None
    return b, proof


def sky(n, count, links, rng):
    rows = [
        [1 if i in p else 2 for i in range(n)] for p in combinations(range(n), n // 2)
    ]

    def fill(b):
        if len(b) == n * n:
            return b
        for row in rng.sample(rows, len(rows)):
            if any(b[i::n].count(t) >= n // 2 for i, t in enumerate(row)):
                continue
            if b and any(
                b[-n + i] == b[-n + i + 1] == row[i] == row[i + 1] for i in range(n - 1)
            ):
                continue
            result = fill(b + row)
            if result:
                return result

    while True:
        answer = fill([])
        pairs = [(i, j) for i in range(n * n) for j in neighbors(n, i) if i < j]
        rng.shuffle(pairs)
        edges, used = [], set()
        for i, j in pairs:
            if len(edges) == links:
                break
            if not {i, j} & used:
                edges.append((i, j, int(answer[i] == answer[j])))
                used.update((i, j))
        b = answer[:]
        for i in rng.sample(range(n * n), n * n):
            b[i] = 0
            if not forecast(n, b, edges):
                b[i] = answer[i]
            if b.count(0) == count:
                break
        if b.count(0) == count and all(not b[i] or not b[j] for i, j, _ in edges):
            proof = forecast(n, b, edges)[1]
            if not links or any(reason >= 4 for _, reason in proof):
                return b, answer, edges, proof


def garden_proof(n, region, edges):
    groups = lines(n) + [[i for i, r in enumerate(region) if r == k] for k in range(n)]
    groups += [[a, b] for a, b, _ in edges]
    sees = [
        {j for j in range(n * n) if max(abs(j // n - i // n), abs(j % n - i % n)) <= 1}
        for i in range(n * n)
    ]
    for group in groups:
        for i in group:
            sees[i].update(group)
    free, lamps, proof = set(range(n * n)), set(), []
    while len(lamps) < n:
        old = len(free)
        for k, group in enumerate(groups):
            if lamps.intersection(group):
                continue
            cells = free.intersection(group)
            if not cells:
                return None
            if len(cells) == 1:
                i = cells.pop()
                lamps.add(i)
                free -= sees[i]
                proof.append((i, 6 + k // n))
                break
            # If every candidate excludes a tile outside this group, remove it.
            free -= set.intersection(*(sees[i] for i in cells)) - cells
        if old == len(free):
            return None
    return [int(i in lamps) for i in range(n * n)], proof


def garden(n, links, rng):
    while True:
        p = rng.sample(range(n), n)
        if any(abs(a - b) <= 1 for a, b in zip(p, p[1:])):
            continue
        lamps = [i * n + a for i, a in enumerate(p)]
        region = [-1] * (n * n)
        for k, i in enumerate(lamps):
            region[i] = k
        for _ in range(n * n - n):
            a, b = rng.choice(
                [
                    (a, b)
                    for a, r in enumerate(region)
                    if r >= 0
                    for b in neighbors(n, a)
                    if region[b] < 0
                ]
            )
            region[b] = region[a]
        edges, used = [], set()
        for a in rng.sample(lamps, n):
            if len(edges) == links:
                break
            choices = [
                b for b in neighbors(n, a) if region[a] != region[b] and b not in used
            ]
            if choices:
                b = rng.choice(choices)
                edges.append((*sorted([a, b]), 0))
                used.update((a, b))
        if len(edges) != links or (links and garden_proof(n, region, [])):
            continue
        result = garden_proof(n, region, edges)
        if result:
            return region, result[0], edges, result[1]


def verify(kind, n, start, goal, edges, proof):
    # Independent enumerators, separate from the human-style proof.
    if kind:
        for k in range(n):
            cells = {i for i, r in enumerate(start) if r == k}
            seen = {min(cells)}
            while True:
                new = seen | {j for i in seen for j in neighbors(n, i) if j in cells}
                if new == seen:
                    break
                seen = new
            assert cells == seen
        solutions = []
        for p in permutations(range(n)):
            if any(abs(a - b) <= 1 for a, b in zip(p, p[1:])):
                continue
            ls = {r * n + c for r, c in enumerate(p)}
            if len({start[i] for i in ls}) == n and all(
                (a in ls) != (b in ls) for a, b, _ in edges
            ):
                solutions.append([int(i in ls) for i in range(n * n)])
        assert solutions == [goal]
        assert garden_proof(n, start, edges) == (goal, proof)
    else:
        groups = lines(n) + blocks(n)
        b = start[:]

        def count():
            if any(
                sum(b[i] == t for i in g) > (n // 2 if k < 2 * n else 3)
                for k, g in enumerate(groups)
                for t in (1, 2)
            ):
                return 0
            if any(b[i] and b[j] and (b[i] == b[j]) != eq for i, j, eq in edges):
                return 0
            if 0 not in b:
                assert b == goal
                return 1
            i = b.index(0)
            total = 0
            for t in (1, 2):
                b[i] = t
                total += count()
            b[i] = 0
            return total

        assert count() == 1
        assert forecast(n, start, edges) == (goal, proof)


def generate():
    rng = Random(8263)
    for k, (n, count, links) in enumerate(
        [
            (4, 6, 0),
            (4, 8, 0),
            (4, 9, 1),
            (4, 10, 2),
            (6, 17, 2),
            (6, 20, 3),
            (6, 22, 4),
            (6, 24, 5),
            (8, 36, 5),
            (8, 40, 7),
        ]
    ):
        yield 0, n, *sky(n, count, links, rng)
    for k, n in enumerate([5, 5, 6, 6, 7, 7, 8, 8, 9, 9]):
        yield 1, n, *garden(n, 0 if k < 6 else 1 + (k >= 8), rng)


def encode(kind, n, start, goal, edges, proof):
    def digits(values):
        return "".join(map(str, values))

    return " ".join(
        map(
            str,
            [
                kind,
                n,
                digits(start),
                digits(goal),
                len(edges),
                *(v for edge in edges for v in edge),
                len(proof),
                *(v for step in proof for v in step),
            ],
        )
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    data = []
    for level in generate():
        print(len(data) + 1, level[1], flush=True)
        verify(*level)
        data.append(encode(*level))
    assert len(set(data)) == 20
    output = "\n".join(data) + "\n"
    if args.check:
        assert OUTPUT.read_text() == output
    else:
        OUTPUT.write_text(output)
