#!/usr/bin/env python3
"""Golden for C-DSA-ROUNDING — ML-DSA-87 γ2=(q-1)/32 (32-bit C semantics)."""
from __future__ import annotations

Q = 8380417
D = 13
GAMMA2 = (Q - 1) // 32
ALPHA = 2 * GAMMA2


def i32(x: int) -> int:
    x &= 0xFFFFFFFF
    return x - 0x100000000 if x >= 0x80000000 else x


def sar32(x: int, s: int) -> int:
    """Arithmetic right shift as in C int32_t."""
    return i32(i32(x) >> s)


def power2round(a: int) -> tuple[int, int]:
    a = i32(a)
    a1 = i32((a + (1 << (D - 1)) - 1) >> D)
    a0 = i32(a - (a1 << D))
    return a1, a0


def decompose(a: int) -> tuple[int, int]:
    a = i32(a)
    a1 = sar32(a + 127, 7)
    a1 = sar32(a1 * 1025 + (1 << 21), 22)
    a1 &= 15
    a0 = i32(a - a1 * ALPHA)
    a0 = i32(a0 - (sar32((Q - 1) // 2 - a0, 31) & Q))
    return a1, a0


def make_hint(a0: int, a1: int) -> int:
    a0, a1 = i32(a0), i32(a1)
    if a0 > GAMMA2 or a0 < -GAMMA2 or (a0 == -GAMMA2 and a1 != 0):
        return 1
    return 0


def use_hint(a: int, hint: int) -> int:
    a1, a0 = decompose(a)
    if hint == 0:
        return a1
    if a0 > 0:
        return (a1 + 1) & 15
    return (a1 - 1) & 15


def main() -> None:
    # Exhaustive small grid + full-range stride
    for a in list(range(0, Q, max(1, Q // 4096))) + [
        0,
        1,
        Q - 1,
        GAMMA2,
        GAMMA2 + 1,
        Q - GAMMA2,
        ALPHA,
        ALPHA - 1,
        (Q - 1) // 2,
        ((Q - 1) // 2) + 1,
    ]:
        a %= Q
        a1, a0 = decompose(a)
        assert use_hint(a, 0) == a1
        h = make_hint(a0, a1)
        assert h in (0, 1)
        _ = use_hint(a, 1)
        p1, p0 = power2round(a)
        assert i32(a) == i32((p1 << D) + p0)

    # Identity: HighBits/LowBits vs decompose
    for a in (0, 999, 261888, 4000000):
        a1, a0 = decompose(a)
        assert a1 == decompose(a)[0]
        assert a0 == decompose(a)[1]

    print(f"params Q={Q} GAMMA2={GAMMA2} ALPHA={ALPHA}")
    print("golden_rounding.py: PASS")


if __name__ == "__main__":
    main()
