#!/usr/bin/env python3
"""Generate ML-DSA poly + author DSA roots/indices bins; golden via reference Oracle."""
from __future__ import annotations
import os, struct
from pathlib import Path
import numpy as np

CASE = Path(__file__).resolve().parents[1]
Q = 8380417
N = 256
SEED = int(os.environ.get("F204_NTT_SEED", "1"))


def _power(a: int, e: int, q: int) -> int:
    r = 1
    while e:
        if e & 1:
            r = r * a % q
        a = a * a % q
        e >>= 1
    return r


def _reverse(v: int, bits: int) -> int:
    r = 0
    for _ in range(bits):
        r = (r << 1) | (v & 1)
        v >>= 1
    return r


def oracle_mldsa(x: np.ndarray) -> np.ndarray:
    """与 thirdparty/aiv-ntt include/reference.hpp Oracle(kem=False) 同构。"""
    out = np.zeros(N, dtype=np.int32)
    for i in range(256):
        root = _power(1753, 2 * _reverse(i, 8) + 1, Q)
        power = 1
        s = 0
        for j in range(256):
            s = (s + power * int(x[j])) % Q
            power = power * root % Q
        out[i] = s
    return out


def _load_cpp_array(path: Path, name: str, dtype) -> np.ndarray:
    import re
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def main() -> None:
    rng = np.random.default_rng(SEED)
    x = rng.integers(0, Q, size=N, dtype=np.int32)
    golden = oracle_mldsa(x)
    tables = CASE / "generated" / "tables.hpp"
    roots = _load_cpp_array(tables, "kDsaRoots", np.int32)
    indices = _load_cpp_array(tables, "kDsaPermutations", np.uint32)
    assert roots.shape == (3072,), roots.shape
    assert indices.shape == (2048,), indices.shape
    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(exist_ok=True)
    out.mkdir(exist_ok=True)
    (inp / "src.bin").write_bytes(x.tobytes())
    (inp / "roots.bin").write_bytes(roots.tobytes())
    (inp / "indices.bin").write_bytes(indices.tobytes())
    (out / "golden.bin").write_bytes(golden.tobytes())
    print(f"gen_data: seed={SEED} wrote input/{{src,roots,indices}}.bin + output/golden.bin")


if __name__ == "__main__":
    main()
