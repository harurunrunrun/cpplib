#!/usr/bin/env python3
# competitive-verifier: DISPLAY hidden

import argparse
from pathlib import Path


def write_case(out_dir, name, height, width, obstacles, sizes):
    rows = [f"{height} {width} {len(obstacles)}"]
    rows.extend(f"{row} {col}" for row, col in obstacles)
    output = [str(len(sizes)), *(str(size) for size in sorted(sizes))]
    (out_dir / f"{name}.in").write_text("\n".join(rows) + "\n", encoding="utf-8")
    (out_dir / f"{name}.out").write_text("\n".join(output) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out-dir", type=Path, required=True)
    out_dir = parser.parse_args().out_dir
    out_dir.mkdir(parents=True, exist_ok=True)

    for suffix in ("in", "out"):
        (out_dir / f"self_test.{suffix}").write_text("", encoding="utf-8")
    write_case(out_dir, "all_blocked", 1, 1, [(0, 0)], [])
    write_case(out_dir, "blocked_row", 4, 3, [(1, 2), (1, 0), (1, 1)], [3, 6])
    write_case(out_dir, "diagonal", 2, 2, [(0, 1), (1, 0)], [1, 1])
    write_case(out_dir, "duplicates", 1, 8, [(0, 5), (0, 1), (0, 5), (0, 2)], [1, 2, 2])
    write_case(out_dir, "large_empty", 10**9, 10**9, [], [10**18])


if __name__ == "__main__":
    main()
