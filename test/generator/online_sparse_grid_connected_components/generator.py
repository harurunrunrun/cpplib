#!/usr/bin/env python3
# competitive-verifier: DISPLAY hidden

import argparse
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out-dir", type=Path, required=True)
    out_dir = parser.parse_args().out_dir
    out_dir.mkdir(parents=True, exist_ok=True)

    for suffix in ("in", "out"):
        (out_dir / f"self_test.{suffix}").write_text("", encoding="utf-8")

    # Adding the second obstacle closes the center column and separates both sides.
    operations = [
        ("? 0 0", 5), ("+ 0 1", 0), ("+ 1 1", 1), ("? 0 0", 2),
        ("? 1 2", 2), ("? 0 1", 0), ("- 0 1", 1), ("? 0 1", 5),
        ("- 1 1", 1), ("? 1 0", 6), ("- 1 1", 0),
    ]
    rows = [f"2 3 2 2 {len(operations)}", "0 1", "0 1"]
    rows.extend(operation for operation, _ in operations)
    (out_dir / "column_barrier.in").write_text("\n".join(rows) + "\n", encoding="utf-8")
    (out_dir / "column_barrier.out").write_text(
        "".join(f"{value}\n" for _, value in operations), encoding="utf-8"
    )


if __name__ == "__main__":
    main()
