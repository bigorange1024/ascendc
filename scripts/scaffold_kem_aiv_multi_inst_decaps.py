#!/usr/bin/env python3
# coding=utf-8
"""脚手架：stable aiv-ntt Decaps → ascendc-tests T23 MULTI_INST 探针（1024/512/768）。

不改 examples/stable；排除 build/out/input/output 等产物。
"""
from __future__ import annotations

import re
import shutil
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]

# (dst_name, src_rel, param_str, K, DK, C, label)
CASES = [
    (
        "probe-f203-aiv-multi-inst-kem-decaps",
        "examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k4",
        "1024",
        4,
        3168,
        1568,
        "ML-KEM-1024",
    ),
    (
        "probe-f203-aiv-multi-inst-kem-decaps-k2",
        "examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k2",
        "512",
        2,
        1632,
        768,
        "ML-KEM-512",
    ),
    (
        "probe-f203-aiv-multi-inst-kem-decaps-k3",
        "examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k3",
        "768",
        3,
        2400,
        1088,
        "ML-KEM-768",
    ),
]

EXCLUDE_NAMES = {
    "build",
    "out",
    "input",
    "output",
    "OPPROF_latest",
    "ascendc_kernels_bbit",
    "stub_reg.log",
    "sim_log",
    ".git",
}
EXCLUDE_SUFFIXES = (".bin", ".o", ".so", ".a", ".log", ".dump", ".pdf")
EXCLUDE_PREFIXES = ("OPPROF_",)


def _should_skip(rel: Path) -> bool:
    parts = rel.parts
    if any(p in EXCLUDE_NAMES for p in parts):
        return True
    name = rel.name
    if name.startswith(EXCLUDE_PREFIXES):
        return True
    if name.endswith(EXCLUDE_SUFFIXES):
        return True
    if name.endswith("-实现方案-customspec.tex"):
        return True
    return False


def copy_tree(src: Path, dst: Path) -> None:
    if dst.exists():
        shutil.rmtree(dst)
    for p in src.rglob("*"):
        if not p.is_file():
            continue
        rel = p.relative_to(src)
        if _should_skip(rel):
            continue
        out = dst / rel
        out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(p, out)


KERNEL_ENTRY = r'''/**
 * @brief 多实例入口：blockDim=N 时 AIV[bid] 跑第 bid 份完整 Decaps。
 * @param nInst 实例数（与 Host blockDim 一致；bid>=nInst 早退）
 */
extern "C" __global__ __aicore__ void aiv_decaps(
    GM_ADDR dkKemGm, GM_ADDR cGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm,
    GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR sHatGm, GM_ADDR uGm, GM_ADDR vGm, GM_ADDR uHatGm,
    GM_ADDR wHatGm, GM_ADDR wGm, GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm, GM_ADDR aHatGm,
    GM_ADDR tHatGm, GM_ADDR yHatGm, GM_ADDR cPrimeGm, GM_ADDR kGm, uint32_t nInst)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);

    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
        return;
    }
    const uint32_t u = static_cast<uint32_t>(bid);

    // per-instance 缓冲步进；LUT（roots/map/gamma）共享，不步进
    GM_ADDR dkI = dkKemGm + u * DK_KEM_BYTES;
    GM_ADDR cI = cGm + u * CT_BYTES;
    GM_ADDR sHatI = sHatGm + u * (K * N * 4);
    GM_ADDR uI = uGm + u * (K * N * 4);
    GM_ADDR vI = vGm + u * (N * 4);
    GM_ADDR uHatI = uHatGm + u * (K * N * 4);
    GM_ADDR wHatI = wHatGm + u * (N * 4);
    GM_ADDR wI = wGm + u * (N * 4);
    GM_ADDR yI = yGm + u * (K * N * 4);
    GM_ADDR e1I = e1Gm + u * (K * N * 4);
    GM_ADDR e2I = e2Gm + u * (N * 4);
    GM_ADDR aHatI = aHatGm + u * (K * K * N * 4);
    GM_ADDR tHatI = tHatGm + u * (K * N * 4);
    GM_ADDR yHatI = yHatGm + u * (K * N * 4);
    GM_ADDR cPrimeI = cPrimeGm + u * CT_BYTES;
    GM_ADDR kI = kGm + u * K_BYTES;

    AivDecaps kernel;
    kernel.Run(dkI, cI, rootsGm, mapGm, invRootsGm, invMapGm, gammaGm, sHatI, uI, vI, uHatI,
               wHatI, wI, yI, e1I, e2I, aHatI, tHatI, yHatI, cPrimeI, kI);
}
'''


def patch_kernel(path: Path) -> None:
    text = path.read_text(encoding="utf-8")
    m = re.search(
        r'extern "C" __global__ __aicore__ void aiv_decaps\([\s\S]*?\n\}\n?\Z',
        text,
    )
    if not m:
        raise SystemExit(f"cannot find aiv_decaps entry in {path}")
    path.write_text(text[: m.start()] + KERNEL_ENTRY, encoding="utf-8")


def write_main(path: Path, k: int, dk: int, c: int, label: str) -> None:
    path.write_text(
        f'''/**
 * @file main.cpp
 * @brief T23 Host：MULTI_INST=N → blockDim=N；每 AIV 一份独立 Decaps I/O。
 *
 * 禁 Host for-loop 串行 launch N 次。LUT 共享；dk/c/workspace/K 按实例打包。
 * 参数组：{label}（k={k}）。
 */
#include "data_utils.h"
#include <cstdlib>
#include <cstring>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_decaps.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_decaps(GM_ADDR dkKemGm, GM_ADDR cGm, GM_ADDR rootsGm, GM_ADDR mapGm,
                           GM_ADDR invRootsGm, GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR sHatGm,
                           GM_ADDR uGm, GM_ADDR vGm, GM_ADDR uHatGm, GM_ADDR wHatGm, GM_ADDR wGm,
                           GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm, GM_ADDR aHatGm, GM_ADDR tHatGm,
                           GM_ADDR yHatGm, GM_ADDR cPrimeGm, GM_ADDR kGm, uint32_t nInst);
#endif

namespace {{
constexpr size_t K = {k};
constexpr size_t N = 256;
constexpr size_t POLY = N * sizeof(int32_t);
constexpr size_t DK_BYTES = {dk};
constexpr size_t C_BYTES = {c};
constexpr size_t K_BYTES = 32;
constexpr size_t S_BYTES = K * POLY;
constexpr size_t AHAT_BYTES = K * K * POLY;
constexpr size_t ROOT_BYTES = 1024 * sizeof(int32_t);
constexpr size_t MAP_BYTES = 1792 * sizeof(uint32_t);
constexpr size_t GAMMA_BYTES = 128 * sizeof(int32_t);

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
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 Decaps instance per AIV; parallel)\\n", nInst,
                blockDim);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    auto alloc = [](size_t n) -> uint8_t * {{
        size_t sz = n > 1024 ? n : 1024;
        uint8_t *p = (uint8_t *)AscendC::GmAlloc(sz);
        std::memset(p, 0, sz);
        return p;
    }};
    uint8_t *dk = alloc(DK_BYTES * nInst);
    uint8_t *c = alloc(C_BYTES * nInst);
    uint8_t *roots = alloc(ROOT_BYTES);
    uint8_t *map = alloc(MAP_BYTES);
    uint8_t *invRoots = alloc(ROOT_BYTES);
    uint8_t *invMap = alloc(MAP_BYTES);
    uint8_t *gamma = alloc(GAMMA_BYTES);
    uint8_t *shat = alloc(S_BYTES * nInst);
    uint8_t *u = alloc(S_BYTES * nInst);
    uint8_t *v = alloc(POLY * nInst);
    uint8_t *uhat = alloc(S_BYTES * nInst);
    uint8_t *what = alloc(POLY * nInst);
    uint8_t *w = alloc(POLY * nInst);
    uint8_t *y = alloc(S_BYTES * nInst);
    uint8_t *e1 = alloc(S_BYTES * nInst);
    uint8_t *e2 = alloc(POLY * nInst);
    uint8_t *ahat = alloc(AHAT_BYTES * nInst);
    uint8_t *that = alloc(S_BYTES * nInst);
    uint8_t *yhat = alloc(S_BYTES * nInst);
    uint8_t *cprime = alloc(C_BYTES * nInst);
    uint8_t *kout = alloc(K_BYTES * nInst);

    size_t rs = 0;
    if (!ReadFile("./input/dk_kem.bin", rs, dk, DK_BYTES * nInst) || rs != DK_BYTES * nInst) {{
        return 1;
    }}
    if (!ReadFile("./input/c.bin", rs, c, C_BYTES * nInst) || rs != C_BYTES * nInst) {{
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

    ICPU_RUN_KF(aiv_decaps, blockDim, dk, c, roots, map, invRoots, invMap, gamma, shat, u, v, uhat,
                what, w, y, e1, e2, ahat, that, yhat, cprime, kout, nInst);

    if (!WriteFile("./output/K.bin", kout, K_BYTES * nInst)) {{
        return 8;
    }}
    AscendC::GmFree((void *)dk);
    AscendC::GmFree((void *)c);
    AscendC::GmFree((void *)roots);
    AscendC::GmFree((void *)map);
    AscendC::GmFree((void *)invRoots);
    AscendC::GmFree((void *)invMap);
    AscendC::GmFree((void *)gamma);
    AscendC::GmFree((void *)shat);
    AscendC::GmFree((void *)u);
    AscendC::GmFree((void *)v);
    AscendC::GmFree((void *)uhat);
    AscendC::GmFree((void *)what);
    AscendC::GmFree((void *)w);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)ahat);
    AscendC::GmFree((void *)that);
    AscendC::GmFree((void *)yhat);
    AscendC::GmFree((void *)cprime);
    AscendC::GmFree((void *)kout);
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

    uint8_t *hdk = nullptr, *hc = nullptr, *hroots = nullptr, *hmap = nullptr;
    uint8_t *hinvR = nullptr, *hinvM = nullptr, *hgamma = nullptr, *hk = nullptr;
    uint8_t *ddk = nullptr, *dc = nullptr, *droots = nullptr, *dmap = nullptr;
    uint8_t *dinvR = nullptr, *dinvM = nullptr, *dgamma = nullptr;
    uint8_t *dshat = nullptr, *du = nullptr, *dv = nullptr, *duhat = nullptr;
    uint8_t *dwhat = nullptr, *dw = nullptr, *dy = nullptr, *de1 = nullptr, *de2 = nullptr;
    uint8_t *dahat = nullptr, *dthat = nullptr, *dyhat = nullptr, *dcprime = nullptr, *dk = nullptr;

    hostAlloc(DK_BYTES * nInst, &hdk);
    hostAlloc(C_BYTES * nInst, &hc);
    hostAlloc(ROOT_BYTES, &hroots);
    hostAlloc(MAP_BYTES, &hmap);
    hostAlloc(ROOT_BYTES, &hinvR);
    hostAlloc(MAP_BYTES, &hinvM);
    hostAlloc(GAMMA_BYTES, &hgamma);
    hostAlloc(K_BYTES * nInst, &hk);

    devAlloc(DK_BYTES * nInst, &ddk);
    devAlloc(C_BYTES * nInst, &dc);
    devAlloc(ROOT_BYTES, &droots);
    devAlloc(MAP_BYTES, &dmap);
    devAlloc(ROOT_BYTES, &dinvR);
    devAlloc(MAP_BYTES, &dinvM);
    devAlloc(GAMMA_BYTES, &dgamma);
    devAlloc(S_BYTES * nInst, &dshat);
    devAlloc(S_BYTES * nInst, &du);
    devAlloc(POLY * nInst, &dv);
    devAlloc(S_BYTES * nInst, &duhat);
    devAlloc(POLY * nInst, &dwhat);
    devAlloc(POLY * nInst, &dw);
    devAlloc(S_BYTES * nInst, &dy);
    devAlloc(S_BYTES * nInst, &de1);
    devAlloc(POLY * nInst, &de2);
    devAlloc(AHAT_BYTES * nInst, &dahat);
    devAlloc(S_BYTES * nInst, &dthat);
    devAlloc(S_BYTES * nInst, &dyhat);
    devAlloc(C_BYTES * nInst, &dcprime);
    devAlloc(K_BYTES * nInst, &dk);

    size_t rs = 0;
    if (!ReadFile("./input/dk_kem.bin", rs, hdk, DK_BYTES * nInst) || rs != DK_BYTES * nInst) {{
        return 1;
    }}
    if (!ReadFile("./input/c.bin", rs, hc, C_BYTES * nInst) || rs != C_BYTES * nInst) {{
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

    CHECK_ACL(aclrtMemcpy(ddk, DK_BYTES * nInst, hdk, DK_BYTES * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dc, C_BYTES * nInst, hc, C_BYTES * nInst, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(droots, ROOT_BYTES, hroots, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dmap, MAP_BYTES, hmap, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvR, ROOT_BYTES, hinvR, ROOT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dinvM, MAP_BYTES, hinvM, MAP_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(dgamma, GAMMA_BYTES, hgamma, GAMMA_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));

    ACLRT_LAUNCH_KERNEL(aiv_decaps)
    (blockDim, stream, ddk, dc, droots, dmap, dinvR, dinvM, dgamma, dshat, du, dv, duhat, dwhat, dw,
     dy, de1, de2, dahat, dthat, dyhat, dcprime, dk, nInst);
    CHECK_ACL(aclrtSynchronizeStream(stream));

    CHECK_ACL(aclrtMemcpy(hk, K_BYTES * nInst, dk, K_BYTES * nInst, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/K.bin", hk, K_BYTES * nInst)) {{
        return 8;
    }}

    CHECK_ACL(aclrtFree(ddk));
    CHECK_ACL(aclrtFree(dc));
    CHECK_ACL(aclrtFree(droots));
    CHECK_ACL(aclrtFree(dmap));
    CHECK_ACL(aclrtFree(dinvR));
    CHECK_ACL(aclrtFree(dinvM));
    CHECK_ACL(aclrtFree(dgamma));
    CHECK_ACL(aclrtFree(dshat));
    CHECK_ACL(aclrtFree(du));
    CHECK_ACL(aclrtFree(dv));
    CHECK_ACL(aclrtFree(duhat));
    CHECK_ACL(aclrtFree(dwhat));
    CHECK_ACL(aclrtFree(dw));
    CHECK_ACL(aclrtFree(dy));
    CHECK_ACL(aclrtFree(de1));
    CHECK_ACL(aclrtFree(de2));
    CHECK_ACL(aclrtFree(dahat));
    CHECK_ACL(aclrtFree(dthat));
    CHECK_ACL(aclrtFree(dyhat));
    CHECK_ACL(aclrtFree(dcprime));
    CHECK_ACL(aclrtFree(dk));
    CHECK_ACL(aclrtFreeHost(hdk));
    CHECK_ACL(aclrtFreeHost(hc));
    CHECK_ACL(aclrtFreeHost(hroots));
    CHECK_ACL(aclrtFreeHost(hmap));
    CHECK_ACL(aclrtFreeHost(hinvR));
    CHECK_ACL(aclrtFreeHost(hinvM));
    CHECK_ACL(aclrtFreeHost(hgamma));
    CHECK_ACL(aclrtFreeHost(hk));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}}
''',
        encoding="utf-8",
    )


def write_gen_data(path: Path, param: str, dk: int, c: int) -> None:
    # 用占位符避免与 Python f/regex 花括号冲突
    tpl = r'''#!/usr/bin/env python3
# coding=utf-8
"""多实例 gen_data：N 份独立 (dk|c) + 共享 NTT 表；每实例 golden_K≡liboqs Decaps。"""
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
DK = __DK__
C = __C__
K = 32
PARAM = "__PARAM__"


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def _one_fixture(seed_d: int, fix: Path) -> tuple[bytes, bytes, bytes]:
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
    dk = (fix / "dk_kem.bin").read_bytes()
    c = (fix / "c.bin").read_bytes()
    k = (fix / "K_decaps.bin").read_bytes()
    k_enc = (fix / "K.bin").read_bytes()
    if k != k_enc:
        raise SystemExit(f"[AD-P] fixture K_decaps != K seed={seed_d}")
    if len(dk) != DK or len(c) != C or len(k) != K:
        raise SystemExit(
            f"bad sizes seed={seed_d} dk={len(dk)} c={len(c)} K={len(k)} "
            f"want dk={DK} c={C} K={K}"
        )
    return dk, c, k


def main() -> None:
    if MULTI_INST < 1 or MULTI_INST > 64:
        raise SystemExit(f"MULTI_INST out of range: {MULTI_INST}")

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

    dk_all = bytearray()
    c_all = bytearray()
    k_all = bytearray()
    seeds: list[int] = []
    for i in range(MULTI_INST):
        seed_d = BASE_SEED + i
        seeds.append(seed_d)
        fix = inp / "liboqs_fixture" / f"i{i}"
        dk, c, k = _one_fixture(seed_d, fix)
        dk_all.extend(dk)
        c_all.extend(c)
        k_all.extend(k)

    (inp / "dk_kem.bin").write_bytes(bytes(dk_all))
    (inp / "c.bin").write_bytes(bytes(c_all))
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    (out / "golden_K.bin").write_bytes(bytes(k_all))
    (out / "meta.txt").write_text(
        f"MULTI_INST={MULTI_INST}\nBASE_SEED={BASE_SEED}\nseeds={seeds}\nPARAM={PARAM}\n",
        encoding="utf-8",
    )
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref Decaps MULTI_INST={MULTI_INST} PARAM={PARAM} BASE_SEED={BASE_SEED}\n",
        encoding="utf-8",
    )
    print(f"[multi-inst] MULTI_INST={MULTI_INST} PARAM={PARAM} seeds={seeds} packed dk|c+tables")


if __name__ == "__main__":
    main()
'''
    path.write_text(
        tpl.replace("__DK__", str(dk)).replace("__C__", str(c)).replace("__PARAM__", param),
        encoding="utf-8",
    )


def write_verify(path: Path) -> None:
    path.write_text(
        '''#!/usr/bin/env python3
# coding=utf-8
"""多实例 verify：每实例 K 切片 ≡ 对应 liboqs golden_K。"""
from __future__ import annotations

import os
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
K = 32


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

    dst = np.fromfile(CASE / "output" / "K.bin", dtype=np.uint8)
    golden = np.fromfile(CASE / "output" / "golden_K.bin", dtype=np.uint8)
    if dst.shape != (K * n,) or golden.shape != (K * n,):
        print(f"[FAIL] K shape dst={dst.shape} golden={golden.shape} want={(K * n,)}")
        return 1

    rc = 0
    for i in range(n):
        a, b = i * K, (i + 1) * K
        diff = np.abs(dst[a:b].astype(np.int16) - golden[a:b].astype(np.int16))
        mx = int(diff.max())
        print(f"[inst {i}] K max={mx}")
        if mx != 0:
            rc = 1
    if rc == 0:
        print(f"[PASS] multi-inst N={n} all K ≡ liboqs max=0")
    else:
        print(f"[FAIL] multi-inst N={n} mismatch")
    return rc


if __name__ == "__main__":
    sys.exit(main())
''',
        encoding="utf-8",
    )


def write_cmake(path: Path, proj: str) -> None:
    path.write_text(
        f'''cmake_minimum_required(VERSION 3.16)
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

set(KERNEL_FILES ${{TEST_ROOT}}/aiv_decaps.cpp)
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
''',
        encoding="utf-8",
    )


def write_run_sh(path: Path, case_name: str) -> None:
    # Reuse keygen probe run.sh with renamed SUCCESS line
    src = REPO / "ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen/run.sh"
    text = src.read_text(encoding="utf-8")
    text = text.replace(
        "probe-f203-aiv-multi-inst-kem-keygen：AIV_ONLY 多实例 KEM.KeyGen（T23）",
        f"{case_name}：AIV_ONLY 多实例 KEM.Decaps（T23）",
    )
    text = text.replace(
        "满卡模型：blockDim=N → N 个 AIV 各跑 1 份完整 KeyGen（GetBlockIdx 步进 I/O）",
        "满卡模型：blockDim=N → N 个 AIV 各跑 1 份完整 Decaps（GetBlockIdx 步进 I/O）",
    )
    text = text.replace(
        f"[SUCCESS] probe-f203-aiv-multi-inst-kem-keygen",
        f"[SUCCESS] {case_name}",
    )
    path.write_text(text, encoding="utf-8")
    path.chmod(0o755)


def write_docs(dst: Path, case_name: str, label: str, param: str) -> None:
    (dst / "README.md").write_text(
        f'''# {case_name}

**T23** · {label} KEM Decaps · **aiv-ntt** · 每 AIV 一份完整算子实例。

| 项 | 值 |
|----|-----|
| 模型 | `blockDim=N` + `GetBlockIdx()` 步进；**并行 N 实例** |
| 非目标 | 单核串行 ×N；改 stable 默认 `blockDim=1` |
| 满卡 | 910B3 量级 `MULTI_INST≤40` |
| 契约 | [`docs/notes/ML-KEM-满卡多实例吞吐模型.md`](../../docs/notes/ML-KEM-满卡多实例吞吐模型.md) |
| 源 | stable aiv-ntt Decaps（{param}）；本探针不晋级 stable |

```bash
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
# 有卡：
MULTI_INST=40 bash run.sh -r npu -v Ascend910B3
```

`cube-ntt` 满卡另案；本探针只锁 **AIV_ONLY** 形状。
''',
        encoding="utf-8",
    )
    (dst / "STATUS.md").write_text(
        f'''# STATUS — {case_name}

| 项 | 值 |
|----|-----|
| 打开项 | **T23**（多实例并行；非算子内双 AIV） |
| 参数 | {label}（param={param}） |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=2`（门禁） |
| 满卡目标 | `MULTI_INST=40`（910B3 量级 AIV） |
| Host CPU | **待测** · `MULTI_INST=2` |
| SIM | **待测** |
| NPU | **待测** |
| 升 Γ / 改 stable | **否** |

更新：2026-09-29
''',
        encoding="utf-8",
    )


def scaffold_one(dst_name: str, src_rel: str, param: str, k: int, dk: int, c: int, label: str) -> Path:
    src = REPO / src_rel
    dst = REPO / "ascendc-tests" / dst_name
    if not src.is_dir():
        raise SystemExit(f"missing source {src}")
    print(f"[scaffold] {src.name} → {dst_name}")
    copy_tree(src, dst)
    patch_kernel(dst / "aiv_decaps.cpp")
    write_main(dst / "main.cpp", k, dk, c, label)
    write_gen_data(dst / "scripts" / "gen_data.py", param, dk, c)
    write_verify(dst / "scripts" / "verify_result.py")
    proj = dst_name.replace("-", "_")
    write_cmake(dst / "CMakeLists.txt", proj)
    write_run_sh(dst / "run.sh", dst_name)
    write_docs(dst, dst_name, label, param)
    # drop leftover stable STATUS noise already overwritten
    return dst


def main() -> None:
    created = []
    for row in CASES:
        created.append(scaffold_one(*row))
    for p in created:
        print(f"OK {p.relative_to(REPO)}")


if __name__ == "__main__":
    main()
