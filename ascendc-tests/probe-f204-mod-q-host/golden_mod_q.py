#!/usr/bin/env python3
"""独立 Python golden：与 f204_mod_q 同语义的 reduce32 / freeze / mont / fqmul。

不依赖 liboqs；供 run.sh 交叉抽检。
"""
from __future__ import annotations

import random
import sys

Q = 8380417
QINV = 58728449  # mod 2**32
R = 1 << 32


def reduce32(a: int) -> int:
    a = a & 0xFFFFFFFF  # force int32 bit pattern then signed
    if a >= 2**31:
        a -= 2**32
    t = (a + (1 << 22)) >> 23
    return a - t * Q


def caddq(a: int) -> int:
    if a < 0:
        a += Q
    return a


def freeze(a: int) -> int:
    return caddq(reduce32(a))


def mod_q(x: int) -> int:
    r = x % Q
    if r < 0:
        r += Q
    return r


def montgomery_reduce(a: int) -> int:
    """与 C++ 一致：t = int32(a * QINV); r = (a - t*Q) >> 32（算术右移）。"""
    t = (a * QINV) & 0xFFFFFFFF
    if t >= 2**31:
        t -= 2**32
    r = (a - t * Q) >> 32
    return r


def fqmul(a: int, b: int) -> int:
    return freeze(montgomery_reduce(a * b))


def main() -> int:
    rng = random.Random(20260925)
    amax = (1 << 31) - (1 << 22) - 1
    for _ in range(50000):
        a = rng.randrange(-amax, amax + 1)
        r = freeze(a)
        g = mod_q(a)
        if r != g:
            print(f"freeze fail a={a} r={r} g={g}", file=sys.stderr)
            return 1

    rinv = pow(R % Q, Q - 2, Q)
    for _ in range(20000):
        a = rng.randrange(-(1 << 40), (1 << 40) + 1)
        r = freeze(montgomery_reduce(a))
        g = mod_q(mod_q(a) * rinv)
        if r != g:
            print(f"mont fail a={a} r={r} g={g}", file=sys.stderr)
            return 1

    for _ in range(20000):
        a = rng.randrange(0, Q)
        b = rng.randrange(0, Q)
        r = fqmul(a, b)
        g = mod_q(a * b * rinv)
        if r != g:
            print(f"fqmul fail a={a} b={b} r={r} g={g}", file=sys.stderr)
            return 1

    assert (Q * QINV) & 0xFFFFFFFF == 1
    print(f"golden_mod_q.py: PASS (q={Q})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
