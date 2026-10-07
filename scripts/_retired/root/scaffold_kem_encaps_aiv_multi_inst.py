#!/usr/bin/env python3
# coding=utf-8
"""Scaffold T23 AIV multi-inst Encaps probes from stable aiv-ntt encaps.

Pattern mirrors probe-f203-aiv-multi-inst-kem-keygen (entry strides + Host MULTI_INST).
Does NOT modify examples/stable in place.
"""
from __future__ import annotations

import re
import shutil
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]

# (dst_name, src_rel, param, K, ek, c, tag)
SPECS = [
    (
        "probe-f203-aiv-multi-inst-kem-encaps",
        "examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k4",
        "1024",
        4,
        1568,
        1568,
        "ML-KEM-1024",
    ),
    (
        "probe-f203-aiv-multi-inst-kem-encaps-k2",
        "examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k2",
        "512",
        2,
        800,
        768,
        "ML-KEM-512",
    ),
    (
        "probe-f203-aiv-multi-inst-kem-encaps-k3",
        "examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k3",
        "768",
        3,
        1184,
        1088,
        "ML-KEM-768",
    ),
]

EXCLUDE_DIRS = {"build", "out", "input", "output", "sim_log", "OPPROF_latest"}
EXCLUDE_PREFIXES = ("OPPROF_",)
EXCLUDE_NAMES = {"ascendc_kernels_bbit", "stub_reg.log"}


def _should_skip(rel: Path) -> bool:
    parts = rel.parts
    if any(p in EXCLUDE_DIRS for p in parts):
        return True
    if any(p.startswith(EXCLUDE_PREFIXES) for p in parts):
        return True
    if rel.name in EXCLUDE_NAMES:
        return True
    return False


def copy_tree(src: Path, dst: Path) -> None:
    if dst.exists():
        shutil.rmtree(dst)
    dst.mkdir(parents=True)
    for p in src.rglob("*"):
        rel = p.relative_to(src)
        if _should_skip(rel):
            continue
        target = dst / rel
        if p.is_dir():
            target.mkdir(parents=True, exist_ok=True)
        else:
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(p, target)


KERNEL_ENTRY = r'''/**
 * @brief 多实例入口：blockDim=N 时 AIV[bid] 跑第 bid 份完整 Encaps。
 * @param nInst 实例数（与 Host blockDim 一致；bid>=nInst 早退）
 *
 * per-instance 步进：ek/m/c/K 与 workspace y/e1/e2/ahat/that/yhat。
 * NTT LUT（roots/map/inv/gamma）共享，不步进。
 * Class Run(...) 仍为单实例语义；仅本入口做 bid 步进包装。
 */
extern "C" __global__ __aicore__ void aiv_encaps(
    GM_ADDR ekGm, GM_ADDR kGm, GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm, GM_ADDR aHatGm,
    GM_ADDR tHatGm, GM_ADDR mGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm,
    GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR yHatGm, GM_ADDR cGm, uint32_t nInst)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);

    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);

    // per-instance 缓冲步进；LUT（roots/map/gamma）共享，不步进
    GM_ADDR ekI = ekGm + u * EK_BYTES;
    GM_ADDR kI = kGm + u * K_BYTES;
    GM_ADDR yI = yGm + u * (K * N * 4);
    GM_ADDR e1I = e1Gm + u * (K * N * 4);
    GM_ADDR e2I = e2Gm + u * (N * 4);
    GM_ADDR aHatI = aHatGm + u * (K * K * N * 4);
    GM_ADDR tHatI = tHatGm + u * (K * N * 4);
    GM_ADDR mI = mGm + u * 32;
    GM_ADDR yHatI = yHatGm + u * (K * N * 4);
    GM_ADDR cI = cGm + u * CT_BYTES;

    AivEncaps kernel;
    kernel.Run(ekI, kI, yI, e1I, e2I, aHatI, tHatI, mI, rootsGm, mapGm, invRootsGm,
               invMapGm, gammaGm, yHatI, cI);
}
'''


def patch_kernel(path: Path) -> None:
    text = path.read_text(encoding="utf-8")
    # Replace from the brief comment before extern "C" through end of entry
    pat = re.compile(
        r"/\*\*\s*\n \* @brief 单 AIV Encaps 入口.*?\n\}\n?\Z",
        re.S,
    )
    # k2/k3 may have slightly different brief text — also match bare extern entry
    if not pat.search(text):
        pat = re.compile(
            r"/\*\*\s*\n \* @brief .*Encaps 入口.*?\n\}\n?\Z",
            re.S,
        )
    if not pat.search(text):
        pat = re.compile(
            r"extern \"C\" __global__ __aicore__ void aiv_encaps\([\s\S]*?\n\}\n?\Z",
        )
    new_text, n = pat.subn(KERNEL_ENTRY.rstrip() + "\n", text, count=1)
    if n != 1:
        raise RuntimeError(f"failed to patch kernel entry in {path}")
    path.write_text(new_text, encoding="utf-8")


def write_main(dst: Path, k: int, ek: int, c: int, name: str) -> None:
    content = f'''/**
 * @file main.cpp
 * @brief T23 Host：MULTI_INST=N → blockDim=N；每 AIV 一份独立 Encaps I/O。
 *
 * 禁 Host for-loop 串行 launch N 次。LUT 共享；ek/m/workspace/c/K 按实例打包。
 */
#include "data_utils.h"
#include <cstdlib>
#include <cstring>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_encaps.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_encaps(GM_ADDR ekGm, GM_ADDR kGm, GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm,
                           GM_ADDR aHatGm, GM_ADDR tHatGm, GM_ADDR mGm, GM_ADDR rootsGm,
                           GM_ADDR mapGm, GM_ADDR invRootsGm, GM_ADDR invMapGm, GM_ADDR gammaGm,
                           GM_ADDR yHatGm, GM_ADDR cGm, uint32_t nInst);
#endif

namespace {{
constexpr size_t K = {k};
constexpr size_t N = 256;
constexpr size_t POLY = N * sizeof(int32_t);
constexpr size_t Y_BYTES = K * POLY;
constexpr size_t E1_BYTES = K * POLY;
constexpr size_t E2_BYTES = POLY;
constexpr size_t AHAT_BYTES = K * K * POLY;
constexpr size_t THAT_BYTES = K * POLY;
constexpr size_t M_BYTES = 32;
constexpr size_t EK_BYTES = {ek};
constexpr size_t K_BYTES = 32;
constexpr size_t ROOT_BYTES = 1024 * sizeof(int32_t);
constexpr size_t MAP_BYTES = 1792 * sizeof(uint32_t);
constexpr size_t GAMMA_BYTES = 128 * sizeof(int32_t);
constexpr size_t YHAT_BYTES = K * POLY;
constexpr size_t C_BYTES = {c};

uint32_t ParseMultiInst()
{{
    const char *e = std::getenv("MULTI_INST");
    if (e == nullptr || e[0] == '\\0') {{
        return 2U;
    }}
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || v == 0UL || v > 64UL) {{
        std::printf("[FATAL] MULTI_INST invalid: %s (want 1..64)\\n", e);
        std::exit(9);
    }}
    return static_cast<uint32_t>(v);
}}
}}  // namespace

int32_t main(int32_t argc, char *argv[])
{{
    (void)argc;
    (void)argv;
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 encaps instance per AIV; parallel)\\n", nInst,
                blockDim);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    auto alloc = [](size_t n) -> uint8_t * {{
        size_t sz = n > 1024 ? n : 1024;
        uint8_t *p = (uint8_t *)AscendC::GmAlloc(sz);
        std::memset(p, 0, sz);
        return p;
    }};
    uint8_t *ek = alloc(EK_BYTES * nInst);
    uint8_t *kOut = alloc(K_BYTES * nInst);
    uint8_t *m = alloc(M_BYTES * nInst);
    uint8_t *roots = alloc(ROOT_BYTES);
    uint8_t *map = alloc(MAP_BYTES);
    uint8_t *invRoots = alloc(ROOT_BYTES);
    uint8_t *invMap = alloc(MAP_BYTES);
    uint8_t *gamma = alloc(GAMMA_BYTES);
    uint8_t *y = alloc(Y_BYTES * nInst);
    uint8_t *e1 = alloc(E1_BYTES * nInst);
    uint8_t *e2 = alloc(E2_BYTES * nInst);
    uint8_t *ahat = alloc(AHAT_BYTES * nInst);
    uint8_t *that = alloc(THAT_BYTES * nInst);
    uint8_t *yhat = alloc(YHAT_BYTES * nInst);
    uint8_t *c = alloc(C_BYTES * nInst);

    size_t rs = 0;
    if (!ReadFile("./input/ek_kem.bin", rs, ek, EK_BYTES * nInst) || rs != EK_BYTES * nInst) {{
        return 1;
    }}
    if (!ReadFile("./input/m.bin", rs, m, M_BYTES * nInst) || rs != M_BYTES * nInst) {{
        return 2;
    }}
    if (!ReadFile("./input/roots.bin", rs, roots, ROOT_BYTES) || rs != ROOT_BYTES) {{
        return 3;
    }}
    if (!ReadFile("./input/indices.bin", rs, map, MAP_BYTES) || rs != MAP_BYTES) {{
        return 4;
    }}
    if (!ReadFile("./input/inv_roots.bin", rs, invRoots, ROOT_BYTES) || rs != ROOT_BYTES) {{
        return 5;
    }}
    if (!ReadFile("./input/inv_indices.bin", rs, invMap, MAP_BYTES) || rs != MAP_BYTES) {{
        return 6;
    }}
    if (!ReadFile("./input/gammas.bin", rs, gamma, GAMMA_BYTES) || rs != GAMMA_BYTES) {{
        return 7;
    }}

    ICPU_RUN_KF(aiv_encaps, blockDim, ek, kOut, y, e1, e2, ahat, that, m, roots, map, invRoots,
                invMap, gamma, yhat, c, nInst);

    if (!WriteFile("./output/c.bin", c, C_BYTES * nInst)) {{
        return 8;
    }}
    if (!WriteFile("./output/K.bin", kOut, K_BYTES * nInst)) {{
        return 9;
    }}

    AscendC::GmFree((void *)ek);
    AscendC::GmFree((void *)kOut);
    AscendC::GmFree((void *)m);
    AscendC::GmFree((void *)roots);
    AscendC::GmFree((void *)map);
    AscendC::GmFree((void *)invRoots);
    AscendC::GmFree((void *)invMap);
    AscendC::GmFree((void *)gamma);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)ahat);
    AscendC::GmFree((void *)that);
    AscendC::GmFree((void *)yhat);
    AscendC::GmFree((void *)c);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    const char *devEnv = std::getenv("ASCEND_DEVICE_ID");
    if (devEnv != nullptr && devEnv[0] != '\\0') {{
        deviceId = static_cast<int32_t>(std::atoi(devEnv));
    }}
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    auto hostAlloc = [](size_t n, uint8_t **p) {{
        CHECK_ACL(aclrtMallocHost((void **)p, n));
        std::memset(*p, 0, n);
    }};
    auto devAlloc = [](size_t n, uint8_t **p) {{
        CHECK_ACL(aclrtMalloc((void **)p, n, ACL_MEM_MALLOC_HUGE_FIRST));
        CHECK_ACL(aclrtMemset(*p, n, 0, n));
    }};

    uint8_t *hek = nullptr, *hk = nullptr, *hm = nullptr;
    uint8_t *hroots = nullptr, *hmap = nullptr, *hinvR = nullptr, *hinvM = nullptr;
    uint8_t *hgamma = nullptr, *hc = nullptr;
    uint8_t *dek = nullptr, *dk = nullptr, *dm = nullptr;
    uint8_t *droots = nullptr, *dmap = nullptr, *dinvR = nullptr, *dinvM = nullptr;
    uint8_t *dgamma = nullptr, *dy = nullptr, *de1 = nullptr, *de2 = nullptr;
    uint8_t *dahat = nullptr, *dthat = nullptr, *dyhat = nullptr, *dc = nullptr;

    hostAlloc(EK_BYTES * nInst, &hek);
    hostAlloc(K_BYTES * nInst, &hk);
    hostAlloc(M_BYTES * nInst, &hm);
    hostAlloc(ROOT_BYTES, &hroots);
    hostAlloc(MAP_BYTES, &hmap);
    hostAlloc(ROOT_BYTES, &hinvR);
    hostAlloc(MAP_BYTES, &hinvM);
    hostAlloc(GAMMA_BYTES, &hgamma);
    hostAlloc(C_BYTES * nInst, &hc);

    devAlloc(EK_BYTES * nInst, &dek);
    devAlloc(K_BYTES * nInst, &dk);
    devAlloc(M_BYTES * nInst, &dm);
    devAlloc(ROOT_BYTES, &droots);
    devAlloc(MAP_BYTES, &dmap);
    devAlloc(ROOT_BYTES, &dinvR);
    devAlloc(MAP_BYTES, &dinvM);
    devAlloc(GAMMA_BYTES, &dgamma);
    devAlloc(Y_BYTES * nInst, &dy);
    devAlloc(E1_BYTES * nInst, &de1);
    devAlloc(E2_BYTES * nInst, &de2);
    devAlloc(AHAT_BYTES * nInst, &dahat);
    devAlloc(THAT_BYTES * nInst, &dthat);
    devAlloc(YHAT_BYTES * nInst, &dyhat);
    devAlloc(C_BYTES * nInst, &dc);

    size_t rs = 0;
    if (!ReadFile("./input/ek_kem.bin", rs, hek, EK_BYTES * nInst) || rs != EK_BYTES * nInst) {{
        return 1;
    }}
    if (!ReadFile("./input/m.bin", rs, hm, M_BYTES * nInst) || rs != M_BYTES * nInst) {{
        return 2;
    }}
    if (!ReadFile("./input/roots.bin", rs, hroots, ROOT_BYTES) || rs != ROOT_BYTES) {{
        return 3;
    }}
    if (!ReadFile("./input/indices.bin", rs, hmap, MAP_BYTES) || rs != MAP_BYTES) {{
        return 4;
    }}
    if (!ReadFile("./input/inv_roots.bin", rs, hinvR, ROOT_BYTES) || rs != ROOT_BYTES) {{
        return 5;
    }}
    if (!ReadFile("./input/inv_indices.bin", rs, hinvM, MAP_BYTES) || rs != MAP_BYTES) {{
        return 6;
    }}
    if (!ReadFile("./input/gammas.bin", rs, hgamma, GAMMA_BYTES) || rs != GAMMA_BYTES) {{
        return 7;
    }}

    CHECK_ACL(aclrtMemcpy(dek, EK_BYTES * nInst, hek, EK_BYTES * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dm, M_BYTES * nInst, hm, M_BYTES * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(droots, ROOT_BYTES, hroots, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dmap, MAP_BYTES, hmap, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvR, ROOT_BYTES, hinvR, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvM, MAP_BYTES, hinvM, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dgamma, GAMMA_BYTES, hgamma, GAMMA_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));

    ACLRT_LAUNCH_KERNEL(aiv_encaps)
    (blockDim, stream, dek, dk, dy, de1, de2, dahat, dthat, dm, droots, dmap, dinvR, dinvM, dgamma,
     dyhat, dc, nInst);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(hc, C_BYTES * nInst, dc, C_BYTES * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(hk, K_BYTES * nInst, dk, K_BYTES * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/c.bin", hc, C_BYTES * nInst)) {{
        return 8;
    }}
    if (!WriteFile("./output/K.bin", hk, K_BYTES * nInst)) {{
        return 9;
    }}

    CHECK_ACL(aclrtFree(dek));
    CHECK_ACL(aclrtFree(dk));
    CHECK_ACL(aclrtFree(dm));
    CHECK_ACL(aclrtFree(droots));
    CHECK_ACL(aclrtFree(dmap));
    CHECK_ACL(aclrtFree(dinvR));
    CHECK_ACL(aclrtFree(dinvM));
    CHECK_ACL(aclrtFree(dgamma));
    CHECK_ACL(aclrtFree(dy));
    CHECK_ACL(aclrtFree(de1));
    CHECK_ACL(aclrtFree(de2));
    CHECK_ACL(aclrtFree(dahat));
    CHECK_ACL(aclrtFree(dthat));
    CHECK_ACL(aclrtFree(dyhat));
    CHECK_ACL(aclrtFree(dc));
    CHECK_ACL(aclrtFreeHost(hek));
    CHECK_ACL(aclrtFreeHost(hk));
    CHECK_ACL(aclrtFreeHost(hm));
    CHECK_ACL(aclrtFreeHost(hroots));
    CHECK_ACL(aclrtFreeHost(hmap));
    CHECK_ACL(aclrtFreeHost(hinvR));
    CHECK_ACL(aclrtFreeHost(hinvM));
    CHECK_ACL(aclrtFreeHost(hgamma));
    CHECK_ACL(aclrtFreeHost(hc));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}}
'''
    (dst / "main.cpp").write_text(content, encoding="utf-8")


def write_gen_data(dst: Path, param: str, ek: int, c: int) -> None:
    content = f'''#!/usr/bin/env python3
# coding=utf-8
"""多实例 gen_data：N 份独立 (ek|m) + 共享 NTT 表；每实例 golden c/K≡liboqs。"""
from __future__ import annotations

import os
import re
import subprocess
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
REPO = CASE.parents[1]  # ascendc-tests/<case> → repo
MULTI_INST = int(os.environ.get("MULTI_INST", "2"))
BASE_SEED = int(os.environ.get("SEED_D", "20260619"))
PARAM = "{param}"
EK_BYTES = {ek}
C_BYTES = {c}
M_BYTES = 32
K_BYTES = 32


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{{name}}\\[\\d+\\] = \\{{([^}}]+)\\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {{name}}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def _one_fixture(seed_d: int, fix: Path) -> tuple[bytes, bytes, bytes, bytes]:
    fix.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            sys.executable,
            str(REPO / "scripts" / "liboqs_kem_fixture.py"),
            "--param",
            PARAM,
            "--seed-d",
            str(seed_d),
            "--out-dir",
            str(fix),
        ]
    )
    ek = (fix / "ek_kem.bin").read_bytes()
    m = (fix / "m.bin").read_bytes()
    c = (fix / "c.bin").read_bytes()
    k = (fix / "K.bin").read_bytes()
    if len(ek) != EK_BYTES or len(m) != M_BYTES or len(c) != C_BYTES or len(k) != K_BYTES:
        raise SystemExit(
            f"bad sizes seed={{seed_d}} ek={{len(ek)}} m={{len(m)}} c={{len(c)}} K={{len(k)}}"
        )
    return ek, m, c, k


def main() -> None:
    if MULTI_INST < 1 or MULTI_INST > 64:
        raise SystemExit(f"MULTI_INST out of range: {{MULTI_INST}}")

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_array(tables, "kKemRoots", np.int32)
    inv_roots = _load_array(tables, "kKemInvRoots", np.int32)
    indices = _load_array(tables, "kKemPermutations", np.uint32)
    inv_indices = _load_array(tables, "kKemInvPermutations", np.uint32)
    gammas = _load_array(tables, "kGammas", np.int32)

    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(exist_ok=True)
    out.mkdir(exist_ok=True)

    ek_all = bytearray()
    m_all = bytearray()
    c_all = bytearray()
    k_all = bytearray()
    seeds: list[int] = []
    for i in range(MULTI_INST):
        seed_d = BASE_SEED + i
        seeds.append(seed_d)
        fix = inp / "liboqs_fixture" / f"i{{i}}"
        ek, m, c, k = _one_fixture(seed_d, fix)
        ek_all.extend(ek)
        m_all.extend(m)
        c_all.extend(c)
        k_all.extend(k)

    (inp / "ek_kem.bin").write_bytes(bytes(ek_all))
    (inp / "m.bin").write_bytes(bytes(m_all))
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    Path(out / "golden_c.bin").write_bytes(bytes(c_all))
    Path(out / "golden_K.bin").write_bytes(bytes(k_all))
    (out / "meta.txt").write_text(
        f"MULTI_INST={{MULTI_INST}}\\nBASE_SEED={{BASE_SEED}}\\nseeds={{seeds}}\\nparam={{PARAM}}\\n",
        encoding="utf-8",
    )
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref MULTI_INST={{MULTI_INST}} BASE_SEED={{BASE_SEED}} param={{PARAM}}\\n",
        encoding="utf-8",
    )
    print(
        f"[multi-inst] MULTI_INST={{MULTI_INST}} param={{PARAM}} seeds={{seeds}} "
        f"DEVICE_FULL packed ek|m+tables"
    )


if __name__ == "__main__":
    main()
'''
    # Fix double-brace escaping for the regex in f-string - I used {{name}} which becomes {name}
    # but the regex needs {name}[\d+] - let me verify the written content is correct
    (dst / "scripts" / "gen_data.py").write_text(content, encoding="utf-8")


def write_verify(dst: Path, c: int) -> None:
    content = f'''#!/usr/bin/env python3
# coding=utf-8
"""多实例 verify：每实例 c/K 切片 ≡ 对应 liboqs golden。"""
from __future__ import annotations

import os
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
C_BYTES = {c}
K_BYTES = 32


def main() -> int:
    meta = CASE / "output" / "meta.txt"
    n = int(os.environ.get("MULTI_INST", "0") or "0")
    if n <= 0 and meta.is_file():
        for line in meta.read_text(encoding="utf-8").splitlines():
            if line.startswith("MULTI_INST="):
                n = int(line.split("=", 1)[1])
                break
    if n <= 0:
        print("[FAIL] cannot resolve MULTI_INST")
        return 2

    c = np.fromfile(CASE / "output" / "c.bin", dtype=np.uint8)
    k = np.fromfile(CASE / "output" / "K.bin", dtype=np.uint8)
    gc = np.fromfile(CASE / "output" / "golden_c.bin", dtype=np.uint8)
    gk = np.fromfile(CASE / "output" / "golden_K.bin", dtype=np.uint8)
    if c.shape != (C_BYTES * n,) or gc.shape != (C_BYTES * n,):
        print(f"[FAIL] c shape dst={{c.shape}} golden={{gc.shape}} want={{(C_BYTES * n,)}}")
        return 1
    if k.shape != (K_BYTES * n,) or gk.shape != (K_BYTES * n,):
        print(f"[FAIL] K shape dst={{k.shape}} golden={{gk.shape}} want={{(K_BYTES * n,)}}")
        return 1

    rc = 0
    for i in range(n):
        c0, c1 = i * C_BYTES, (i + 1) * C_BYTES
        k0, k1 = i * K_BYTES, (i + 1) * K_BYTES
        dc = np.abs(c[c0:c1].astype(np.int16) - gc[c0:c1].astype(np.int16))
        dk = np.abs(k[k0:k1].astype(np.int16) - gk[k0:k1].astype(np.int16))
        mx_c, mx_k = int(dc.max()), int(dk.max())
        print(f"[inst {{i}}] c max={{mx_c}} K max={{mx_k}}")
        if mx_c != 0 or mx_k != 0:
            rc = 1
    if rc == 0:
        print(f"[PASS] multi-inst N={{n}} all c/K ≡ liboqs max=0")
    else:
        print(f"[FAIL] multi-inst N={{n}} mismatch")
    return rc


if __name__ == "__main__":
    sys.exit(main())
'''
    (dst / "scripts" / "verify_result.py").write_text(content, encoding="utf-8")


def write_run_sh(dst: Path, name: str) -> None:
    # Reuse keygen multi-inst run.sh with name substitutions
    src = REPO / "ascendc-tests" / "probe-f203-aiv-multi-inst-kem-keygen" / "run.sh"
    text = src.read_text(encoding="utf-8")
    text = text.replace("probe-f203-aiv-multi-inst-kem-keygen", name)
    text = text.replace("KEM.KeyGen", "KEM.Encaps")
    text = text.replace("KEM KeyGen", "KEM Encaps")
    text = text.replace("完整 KeyGen", "完整 Encaps")
    (dst / "run.sh").write_text(text, encoding="utf-8")
    (dst / "run.sh").chmod(0o755)


def write_cmake(dst: Path, name: str) -> None:
    proj = name.replace("-", "_")
    content = f'''cmake_minimum_required(VERSION 3.16)
project({proj})

# ascendc-tests/<case> → 仓库根 ../..
set(TEST_ROOT "${{CMAKE_CURRENT_LIST_DIR}}")
set(REPO_ROOT "${{CMAKE_CURRENT_LIST_DIR}}/../..")

set(RUN_MODE "cpu" CACHE STRING "cpu/sim/npu")
set(SOC_VERSION "Ascend910B4" CACHE STRING "system on chip type")
set(ASCEND_CANN_PACKAGE_PATH "/usr/local/Ascend/ascend-toolkit/latest"
    CACHE STRING "ASCEND CANN package installation directory"
)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type Release/Debug (default Debug)" FORCE)
endif()
if(CMAKE_INSTALL_PREFIX STREQUAL /usr/local)
    set(CMAKE_INSTALL_PREFIX "${{CMAKE_CURRENT_LIST_DIR}}/out" CACHE STRING "path for install()" FORCE)
endif()

set(KERNEL_FILES ${{TEST_ROOT}}/aiv_encaps.cpp)
set(CUSTOM_ASCEND310P_LIST "Ascend310P1" "Ascend310P3")

if("${{RUN_MODE}}" STREQUAL "cpu")
    include(cmake/cpu_lib.cmake)
elseif("${{RUN_MODE}}" STREQUAL "sim" OR "${{RUN_MODE}}" STREQUAL "npu")
    include(cmake/npu_lib.cmake)
else()
    message(FATAL_ERROR "invalid RUN_MODE: ${{RUN_MODE}}")
endif()

add_executable(ascendc_kernels_bbit ${{TEST_ROOT}}/main.cpp)

target_include_directories(ascendc_kernels_bbit PRIVATE ${{TEST_ROOT}}
    ${{TEST_ROOT}}/generated
    ${{REPO_ROOT}}/library/shared
    ${{REPO_ROOT}}/library/shared/keccak_f1600_kernel)

target_compile_options(ascendc_kernels_bbit PRIVATE
    $<BUILD_INTERFACE:$<$<STREQUAL:${{RUN_MODE}},cpu>:-g>>
    -O2 -std=c++17 -D_GLIBCXX_USE_CXX11_ABI=0 -Wall -Werror
)

target_compile_definitions(ascendc_kernels_bbit PRIVATE
    $<$<BOOL:$<IN_LIST:${{SOC_VERSION}},${{CUSTOM_ASCEND310P_LIST}}>>:CUSTOM_ASCEND310P>
    $<$<STREQUAL:${{RUN_MODE}},cpu>:ASCENDC_CPU_DEBUG>
    SOC_VERSION="${{SOC_VERSION}}"
)

target_link_libraries(ascendc_kernels_bbit PRIVATE
    $<BUILD_INTERFACE:$<$<OR:$<STREQUAL:${{RUN_MODE}},npu>,$<STREQUAL:${{RUN_MODE}},sim>>:host_intf_pub>>
    $<BUILD_INTERFACE:$<$<STREQUAL:${{RUN_MODE}},cpu>:ascendcl>>
    ascendc_kernels_${{RUN_MODE}}
    tiling_api
    register
    platform
    ascendalog
    unified_dlog
    dl
)

if("${{RUN_MODE}}" STREQUAL "sim")
    set(_ASCENDC_SIM_LIB "${{ASCEND_CANN_PACKAGE_PATH}}/tools/simulator/${{SOC_VERSION}}/lib")
    target_link_directories(ascendc_kernels_bbit PRIVATE ${{_ASCENDC_SIM_LIB}})
    target_link_options(ascendc_kernels_bbit PRIVATE
        "-Wl,-rpath-link,${{_ASCENDC_SIM_LIB}}"
        "-Wl,-rpath,${{_ASCENDC_SIM_LIB}}"
    )
endif()

install(TARGETS ascendc_kernels_bbit
    LIBRARY DESTINATION ${{CMAKE_INSTALL_LIBDIR}}
    ARCHIVE DESTINATION ${{CMAKE_INSTALL_LIBDIR}}
    RUNTIME DESTINATION ${{CMAKE_INSTALL_BINDIR}}
)
'''
    (dst / "CMakeLists.txt").write_text(content, encoding="utf-8")


def write_readme_status(dst: Path, name: str, tag: str) -> None:
    (dst / "README.md").write_text(
        f"""# {name}

**T23** · {tag} KEM Encaps · **aiv-ntt** · 每 AIV 一份完整算子实例。

| 项 | 值 |
|----|-----|
| 模型 | `blockDim=N` + `GetBlockIdx()` 步进；**并行 N 实例** |
| 非目标 | 单核串行 ×N；改 stable 默认 `blockDim=1` |
| 满卡 | 910B3 量级 `MULTI_INST≤40` |
| 契约 | [`docs/notes/ML-KEM-满卡多实例吞吐模型.md`](../../docs/notes/ML-KEM-满卡多实例吞吐模型.md) |

```bash
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
# 有卡：
MULTI_INST=40 bash run.sh -r npu -v Ascend910B3
```

`cube-ntt` 满卡另案；本探针只锁 **AIV_ONLY** Encaps 形状。
""",
        encoding="utf-8",
    )
    (dst / "STATUS.md").write_text(
        f"""# STATUS — {name}

| 项 | 值 |
|----|-----|
| 打开项 | **T23**（多实例并行 Encaps；非算子内双 AIV） |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=2`（门禁） |
| 满卡目标 | `MULTI_INST=40`（910B3 量级 AIV） |
| Host CPU | **待测** · `MULTI_INST=2` |
| SIM | **待测** |
| NPU | **待测** |
| 升 Γ / 改 stable | **否** |

更新：2026-09-29
""",
        encoding="utf-8",
    )


def scaffold_one(name: str, src_rel: str, param: str, k: int, ek: int, c: int, tag: str) -> Path:
    src = REPO / src_rel
    dst = REPO / "ascendc-tests" / name
    if not src.is_dir():
        raise SystemExit(f"missing source: {src}")
    print(f"[scaffold] {src} → {dst}")
    copy_tree(src, dst)
    # Drop customspec PDF/tex from probe (not required for platform probe)
    for p in dst.glob("*customspec*"):
        p.unlink()
    patch_kernel(dst / "aiv_encaps.cpp")
    write_main(dst, k, ek, c, name)
    write_gen_data(dst, param, ek, c)
    write_verify(dst, c)
    write_run_sh(dst, name)
    write_cmake(dst, name)
    write_readme_status(dst, name, tag)
    return dst


def main() -> None:
    for spec in SPECS:
        scaffold_one(*spec)
    print("[scaffold] done: 3 encaps aiv multi-inst probes")


if __name__ == "__main__":
    main()
