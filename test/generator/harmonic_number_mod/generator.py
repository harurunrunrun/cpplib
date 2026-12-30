#!/usr/bin/env python3
# competitive-verifier: DISPLAY hidden

import argparse
import random
from pathlib import Path


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out-dir", required=True, type=Path)
    args = parser.parse_args()
    args.out_dir.mkdir(parents=True, exist_ok=True)

    rng = random.Random(160387)
    cases = []
    for p in (65521, 65537):
        sums = [0]
        for i in range(1, p):
            sums.append((sums[-1] + pow(i, -1, p)) % p)
        boundary = p // 32
        fixed = [0, 1, p - 2, p - 1]
        fixed += [boundary + offset for offset in (-1, 0, 1, 63, 64, 65)]
        for n in fixed + rng.sample(range(p), 64):
            cases.append((p, n, sums[n]))

    for p in (998244353, 1000000007, 2147483647):
        # Eisenstein's congruence gives H_{(p-1)/2} = -2 q_p(2) modulo p.
        half = p // 2
        quotient = (pow(2, p - 1, p * p) - 1) // p
        for offset in (0, 1, 1023, 10007):
            tail = sum(pow(i, -1, p) for i in range(half - offset + 1, half + 1))
            cases.append((p, half - offset, (-2 * quotient - tail) % p))
        cases.extend([(p, p - 2, 1), (p, p - 1, 0)])

    inputs = [str(len(cases))] + [f"{p} {n}" for p, n, _ in cases]
    outputs = [str(value) for _, _, value in cases]
    (args.out_dir / "case_00.in").write_text("\n".join(inputs) + "\n", encoding="utf-8")
    (args.out_dir / "case_00.out").write_text("\n".join(outputs) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
