#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成 INTT 输入 / 根表 bin；golden = Dilithium invntt_tomont ∘ caddq。"""
from __future__ import annotations

import os
import re
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(CASE / "scripts"))
from gen_intt_tables import (  # noqa: E402
    F,
    N,
    Q,
    caddq,
    invntt_classic_caddq,
)

SEED = int(os.environ.get("F204_INTT_SEED", "1"))


def _load_cpp_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text(encoding="utf-8")
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def main() -> None:
    # 确保表已生成
    import gen_intt_tables as git

    if git.main() != 0:
        raise SystemExit("gen_intt_tables failed")

    rng = np.random.default_rng(SEED)
    x = rng.integers(0, Q, size=N, dtype=np.int32)
    golden = invntt_classic_caddq(x)

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_cpp_array(tables, "kInttRoots", np.int32)
    scale_f = _load_cpp_array(tables, "kInttScaleF", np.int32)
    indices = _load_cpp_array(tables, "kInttPermutations", np.uint32)
    assert roots.shape == (3072,), roots.shape
    assert scale_f.shape == (384,), scale_f.shape
    assert indices.shape == (2048,), indices.shape

    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(exist_ok=True)
    out.mkdir(exist_ok=True)
    (inp / "src.bin").write_bytes(x.tobytes())
    (inp / "roots.bin").write_bytes(roots.tobytes())
    (inp / "scale_f.bin").write_bytes(scale_f.tobytes())
    (inp / "indices.bin").write_bytes(indices.tobytes())
    (out / "golden.bin").write_bytes(golden.tobytes())
    print(
        f"gen_data: seed={SEED} f={F} wrote input/{{src,roots,scale_f,indices}}.bin "
        f"+ output/golden.bin (Dilithium invntt_tomont∘caddq)"
    )


if __name__ == "__main__":
    main()
