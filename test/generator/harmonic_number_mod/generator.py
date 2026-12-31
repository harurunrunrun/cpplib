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
        fixed = [0, 1, p - 2, p - 1]
        for m in (3, 5, 16, 24, 32):
            fixed += [p // m + offset for offset in (-1, 0, 1, 63, 64, 65)]
        for n in fixed + rng.sample(range(p), 64):
            cases.append((p, n, sums[n]))

    for p, m, block, limit in (
        (998244353, 512, 1024, 262144),
        (1000000007, 504, 1024, 1048576),
        (2147483647, 768, 2048, 1048576),
    ):
        # Eisenstein's congruence gives H_{(p-1)/2} = -2 q_p(2) modulo p.
        half = p // 2
        quotient = (pow(2, p - 1, p * p) - 1) // p
        value = -2 * quotient % p
        start = half
        offsets = [0, 1, 2, 3, 4, 5, 1023, 8191, 8192, 8193, 8194, 10007]
        # Revisit one region at distinct points, then check both sides of a block boundary.
        offsets += [limit - 1, limit, limit + 1, limit + 2, limit + 3]
        offsets += [limit + 3001 * i for i in range(1, 81)]
        left = (m // 2 - 1) * p // m
        edge = half - left - block
        offsets += [edge - 1, edge, edge + 1]
        for offset in offsets:
            end = half - offset
            num, den = 0, 1
            for i in range(end + 1, start + 1):
                num = (num * i + den) % p
                den = den * i % p
            value = (value - num * pow(den, -1, p)) % p
            cases.append((p, end, value))
            start = end
        cases.extend([(p, p - 1 - end, value), (p, p - 2, 1), (p, p - 1, 0)])

    # Reference values from the linear recurrence A_i = i*A_(i-1) + (i-1)!, H_i = A_i/i!.
    cases.extend([
        (998244353, 3866623, 722294941),
        (998244353, 314159265, 413014211),
        (1000000007, 1984125, 669166302),
        (1000000007, 1984126, 386860136),
        (1000000007, 1984127, 386860640),
        (1000000007, 498015876, 623569368),
        (1000000007, 7751938, 736208840),
        (1000000007, 15503876, 74189746),
        (1000000007, 7812500, 914197521),
        (1000000007, 7686401, 955281710),
        (1000000007, 3873481, 106899120),
        (1000000007, 678901234, 319237904),
        (2047813147, 2844183, 670164782),
        (2047813147, 2844184, 264900410),
        (2047813147, 2844185, 1733143812),
        (2047813147, 1021062388, 290378735),
        (2147483647, 2796202, 1195225967),
        (2147483647, 1070945620, 938837645),
        (2147483647, 16647160, 1360362527),
        (2147483647, 33294320, 1512163527),
        (2147483647, 16777215, 874157722),
        (2147483647, 16581623, 528107252),
        (2147483647, 678901234, 300922091),
    ])

    inputs = [str(len(cases))] + [f"{p} {n}" for p, n, _ in cases]
    outputs = [str(value) for _, _, value in cases]
    (args.out_dir / "case_00.in").write_text("\n".join(inputs) + "\n", encoding="utf-8")
    (args.out_dir / "case_00.out").write_text("\n".join(outputs) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
