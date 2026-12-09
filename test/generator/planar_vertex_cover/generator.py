#!/usr/bin/env python3
# competitive-verifier: DISPLAY hidden

from __future__ import annotations

import argparse
import itertools
import random
from pathlib import Path

Case = tuple[int, list[tuple[int, int]], int]


def exact(n: int, edges: list[tuple[int, int]]) -> int:
    edge_masks = [(1 << u) | (1 << v) for u, v in edges]
    for size in range(n + 1):
        for vertices in itertools.combinations(range(n), size):
            mask = sum(1 << v for v in vertices)
            if all(mask & edge for edge in edge_masks):
                return size
    raise AssertionError("no vertex cover")


def write_cases(out_dir: Path, name: str, cases: list[Case]) -> None:
    lines = [str(len(cases))]
    for n, edges, optimum in cases:
        lines.append(f"{n} {len(edges)} {optimum}")
        lines.extend(f"{u} {v}" for u, v in edges)
    (out_dir / f"{name}.in").write_text("\n".join(lines) + "\n", encoding="utf-8")
    (out_dir / f"{name}.out").write_text("OK\n", encoding="utf-8")


def stacked_graph(n: int, rng: random.Random) -> list[tuple[int, int]]:
    # Inserting a vertex into a triangular face preserves planarity.
    faces = [(0, 1, 2), (0, 2, 1)]
    edges = [(0, 1), (1, 2), (2, 0)]
    for v in range(3, n):
        a, b, c = faces.pop(rng.randrange(len(faces)))
        edges.extend([(v, a), (v, b), (v, c)])
        faces.extend([(a, b, v), (b, c, v), (c, a, v)])
    labels = list(range(n))
    rng.shuffle(labels)
    edges = [(labels[u], labels[v]) for u, v in edges if rng.randrange(5)]
    if edges:
        u, v = rng.choice(edges)
        edges.extend([(u, v), (v, u)])
    if rng.randrange(4) == 0:
        v = rng.randrange(n)
        edges.append((v, v))
    rng.shuffle(edges)
    return edges


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out-dir", required=True, type=Path)
    args = parser.parse_args()
    args.out_dir.mkdir(parents=True, exist_ok=True)

    small: list[Case] = [(0, [], 0), (10, [], 0), (1, [(0, 0)], 1)]
    # Every simple graph on five vertices except K5 is planar.
    pairs = list(itertools.combinations(range(5), 2))
    for mask in range(1 << len(pairs)):
        edges = [edge for i, edge in enumerate(pairs) if mask >> i & 1]
        optimum = -1 if len(edges) == len(pairs) else exact(5, edges)
        small.append((5, edges, optimum))
    small.append((6, [(u, v) for u in range(3) for v in range(3, 6)], -1))
    small.append((2, [(0, 2)], -2))
    write_cases(args.out_dir, "small", small)

    rng = random.Random(20261209)
    random_cases: list[Case] = []
    for _ in range(240):
        n = rng.randint(3, 15)
        edges = stacked_graph(n, rng)
        random_cases.append((n, edges, exact(n, edges)))
    write_cases(args.out_dir, "random", random_cases)

    # Even-width grids have a perfect matching and a bipartite cover of
    # size n/2. Paths have optimum floor(n/2), and a nonempty star has 1.
    large: list[Case] = []
    for rows, columns in [(3, 4), (10, 12), (50, 60)]:
        edges = []
        for r in range(rows):
            for c in range(columns):
                v = r * columns + c
                if r + 1 < rows:
                    edges.append((v, v + columns))
                if c + 1 < columns:
                    edges.append((v, v + 1))
        large.append((rows * columns, edges, rows * columns // 2))
    n = 4000
    large.append((n, [(v - 1, v) for v in range(1, n)], n // 2))
    large.append((n, [(0, v) for v in range(1, n)], 1))
    write_cases(args.out_dir, "large", large)


if __name__ == "__main__":
    main()
