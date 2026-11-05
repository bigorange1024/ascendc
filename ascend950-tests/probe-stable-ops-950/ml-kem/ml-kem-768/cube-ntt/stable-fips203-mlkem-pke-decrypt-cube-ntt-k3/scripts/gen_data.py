#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 PKE Decrypt（FIPS 203 Alg.15） · cube-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=3 η1=2；调用方 run.sh。
"""gen_data — DN16 Decrypt 1-launch：dk_pke+c → golden_m（ML-KEM-768）。

权威：liboqs_kem_fixture --param 768；dk_pke=dk_kem[:1152]；c/m 来自 fixture。
输入：dk_pke.bin / c.bin / zetas.bin / gammas.bin / mat_a.bin / mat_b.bin
输出：golden_m.bin；禁预喂最终 m 到设备 input。
"""
from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """自本脚本向上定位仓库根（HiDevLab 精简同步可能无 AGENTS.md）。"""
    p = start.resolve()
    for d in [p, *p.parents]:
        scripts = d / "scripts"
        if not scripts.is_dir():
            continue
        # any of these is enough; AGENTS.md is optional on slim remotes
        if (
            (d / "AGENTS.md").is_file()
            or (scripts / "liboqs_kem_fixture.py").is_file()
            or (scripts / "ascend950" / "use-cann91.sh").is_file()
        ):
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")


import numpy as np

_SCRIPT = Path(__file__).resolve().parent
_CASE = _SCRIPT.parent
_REPO = _repo_root(_CASE)
sys.path.insert(0, str(_SCRIPT))
from topology_math import load_zetas_gammas  # noqa: E402

SEED_D = int(os.environ.get("SEED_D", "20260619"))
DK_BYTES = 1152
C_BYTES = 1088
M_BYTES = 32


def main() -> int:
    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    # —— 步骤1：liboqs 夹具目录——

    fix = inp / "liboqs_fixture"
    fix.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            sys.executable,
            str(_REPO / "scripts" / "liboqs_kem_fixture.py"),
            "--param",
            "768",
            "--seed-d",
            str(SEED_D),
            "--out-dir",
            str(fix),
        ]
    )
    dk = (fix / "dk_kem.bin").read_bytes()[:DK_BYTES]
    c = (fix / "c.bin").read_bytes()
    m = (fix / "m.bin").read_bytes()
    if len(dk) != DK_BYTES or len(c) != C_BYTES or len(m) != M_BYTES:
        raise SystemExit(f"[BLOCKED] fixture sizes dk={len(dk)} c={len(c)} m={len(m)}")

    (inp / "dk_pke.bin").write_bytes(dk)
    (inp / "c.bin").write_bytes(c)
    (out / "golden_m.bin").write_bytes(m)
    (out / "plain_m.bin").write_bytes(m)
    # verify_result 硬要求首行 == liboqs（禁 host_fips 假绿）
    (out / "cross_backend.txt").write_text(
        f"liboqs\nliboqs_kem_fixture --param 768 SEED_D={SEED_D}\n", encoding="utf-8"
    )

    zetas_list, gammas_list = load_zetas_gammas()
    np.asarray(zetas_list, dtype=np.int32).tofile(inp / "zetas.bin")
    np.asarray(gammas_list, dtype=np.int32).tofile(inp / "gammas.bin")
    cube_rng = np.random.default_rng(SEED_D + 17)
    cube_rng.integers(-8, 9, size=(16, 32), dtype=np.int8).tofile(inp / "mat_a.bin")
    cube_rng.integers(-8, 9, size=(32, 32), dtype=np.int8).tofile(inp / "mat_b.bin")

    print(
        f"[gen_data] SEED_D={SEED_D} dk={DK_BYTES} c={C_BYTES} "
        f"golden_m via liboqs_kem_fixture OK hex={m.hex()[:16]}…"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
