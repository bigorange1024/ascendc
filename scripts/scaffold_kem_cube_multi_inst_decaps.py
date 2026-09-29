#!/usr/bin/env python3
# coding=utf-8
"""脚手架：stable cube-ntt Decaps → ascendc-tests T23 MULTI_INST 探针（1024/512/768）。

SyncAll 策略（相对 KeyGen）：
  DecPhaseBody / EncComputePhaseBody 内部含 SyncAll → 全体核必须进入；
  工作分支用 active 门控，SyncAll 保持无条件。
"""
from __future__ import annotations

import re
import shutil
import textwrap
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]

CASES = [
    {
        "dst": "probe-f203-cube-multi-inst-kem-decaps",
        "src": "examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k4",
        "param": "1024",
        "k": 4,
        "dk": 3168,
        "c": 1568,
        "bench": 4,
        "label": "ML-KEM-1024",
    },
    {
        "dst": "probe-f203-cube-multi-inst-kem-decaps-k2",
        "src": "examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k2",
        "param": "512",
        "k": 2,
        "dk": 1632,
        "c": 768,
        "bench": 2,
        "label": "ML-KEM-512",
    },
    {
        "dst": "probe-f203-cube-multi-inst-kem-decaps-k3",
        "src": "examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k3",
        "param": "768",
        "k": 3,
        "dk": 2400,
        "c": 1088,
        "bench": 3,
        "label": "ML-KEM-768",
    },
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
    "cceprint",
    "npuchk",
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


def write_fused(dst: Path, case: dict) -> None:
    k = case["k"]
    c = case["c"]
    dk = case["dk"]
    a_hat = k * k * 256 * 4
    vec = k * 256 * 4
    poly = 256 * 4
    text = f'''/**
 * T23 · cube-ntt 多实例 Decaps：blockDim=N → N 个 AIC 各跑 1 份完整 KEM.Decaps。
 * {case["label"]}（k={k}）。与 KeyGen cube multi-inst 同构：
 *   MIX_AIC_1_2；aicIdx = AIC?raw:raw/2；active=aicIdx<nInst；
 *   禁在任一 SyncAll 前 return（Decaps 多段 SyncAll，全体核必须到达）。
 * SyncAll 笔记：DecPhaseBody / EncComputePhaseBody 内含 SyncAll → 全体进入；
 *   业务工作用 active 门控；阶段间 SyncAll 在 fused 入口无条件执行。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "dec_inc/dec_tiling.h"
#include "dec_phase.hpp"
#include "decaps_g_decode_phase.hpp"
#include "enc_prep_phase.hpp"
#include "enc_compute_phase.hpp"
#include "decaps_fo_tail_phase.hpp"

namespace {{
constexpr uint32_t kSharedBytes = 32U;
constexpr uint32_t kMsgBytes = 32U;
constexpr uint32_t kRBytes = 32U;
constexpr uint32_t kRhoBytes = 32U;
constexpr uint32_t kCipherBytes = {c}U;
constexpr uint32_t kDkKemBytes = {dk}U;
constexpr uint32_t kAHatBytes = {a_hat}U;
constexpr uint32_t kVecBytes = {vec}U;
constexpr uint32_t kPolyBytes = {poly}U;
constexpr uint32_t kDecWsBytes = static_cast<uint32_t>(d09::wssize);
constexpr uint32_t kScratchBytes = 4U * kVecBytes + 2U * kPolyBytes;
}}  // namespace

extern "C" __global__ __aicore__ void dp07_decaps_fused_1(
    GM_ADDR K_out, GM_ADDR c_prime, GM_ADDR dk_kem, GM_ADDR c_in, GM_ADDR m_prime, GM_ADDR k_prime,
    GM_ADDR dec_ws, GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR rho,
    GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch,
    int32_t k, int32_t n, int32_t q, int32_t nonce0, TilingData tiling, uint32_t nInst,
    uint32_t wsNttBytes)
{{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // MIX：AIC 的 GetBlockIdx()=AIC 号；AIV 的 GetBlockIdx()=全局 AIV 号（每 AIC 两个 → /2）
    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t rawIdx = static_cast<int32_t>(AscendC::GetBlockIdx());
    const int32_t aicIdx = AIC ? rawIdx : (rawIdx / 2);
    const bool active = (aicIdx >= 0 && static_cast<uint32_t>(aicIdx) < nInst);
    const uint32_t u = active ? static_cast<uint32_t>(aicIdx) : 0U;
    const int32_t subBlockID = static_cast<int32_t>(AscendC::GetSubBlockIdx());

    // 每实例步进；gammas/tiling 共享
    GM_ADDR kI = K_out + u * kSharedBytes;
    GM_ADDR cPrimeI = c_prime + u * kCipherBytes;
    GM_ADDR dkI = dk_kem + u * kDkKemBytes;
    GM_ADDR cI = c_in + u * kCipherBytes;
    GM_ADDR mPrimeI = m_prime + u * kMsgBytes;
    GM_ADDR kPrimeI = k_prime + u * kSharedBytes;
    GM_ADDR decWsI = dec_ws + u * kDecWsBytes;
    GM_ADDR aHatI = a_hat + u * kAHatBytes;
    GM_ADDR yI = y_out + u * kVecBytes;
    GM_ADDR e1I = e1_out + u * kVecBytes;
    GM_ADDR e2I = e2_out + u * kPolyBytes;
    GM_ADDR rhoI = rho + u * kRhoBytes;
    GM_ADDR rI = r + u * kRBytes;
    GM_ADDR tPubI = t_pub + u * kVecBytes;
    GM_ADDR wsNttI = ws_ntt + u * wsNttBytes;
    GM_ADDR wsInttI = ws_intt + u * wsNttBytes;
    GM_ADDR scratchI = scratch + u * kScratchBytes;

    // -------- PhaseD：Decrypt（全体进入；内部 SyncAll 无条件；工作 active 门控）--------
    dp07_dec::DecPhaseBody(mPrimeI, dkI, cI, decWsI, active);
    // Decrypt CrossCore 结束后全局屏障（全体核；含 inactive）
    AscendC::SyncAll();

    // -------- PhaseG：AIV0 G+Decode+Prep；仅 active 实例写 GM --------
    if (active && !AIC && subBlockID == 0) {{
        decaps_g_decode::DecapsGDecodePhaseBody(dkI, mPrimeI, kPrimeI, rI, rhoI, tPubI);
        AscendC::PipeBarrier<PIPE_ALL>();
        EncPrepPhaseBody(aHatI, yI, e1I, e2I, rhoI, rI, k, n, q, nonce0);
        AscendC::PipeBarrier<PIPE_ALL>();
    }}
    AscendC::SyncAll();

    // -------- PhaseE：Re-Encrypt（全体进入；内部 SyncAll 无条件）--------
    enc_compute_phase::EncComputePhaseBody(cPrimeI, yI, aHatI, tPubI, gammas, e1I, e2I, mPrimeI,
                                           wsNttI, wsInttI, scratchI, tiling, active);
    AscendC::SyncAll();

    // -------- PhaseFO：AIV0 选路写 K（仅 active）--------
    if (active && !AIC && subBlockID == 0) {{
        decaps_fo_tail::DecapsFoTailPhaseBody(cI, cPrimeI, kPrimeI, dkI, kI);
    }}
}}
'''
    (dst / "dp07_decaps_fused_1.cpp").write_text(text, encoding="utf-8")


def patch_dec_phase(dst: Path) -> None:
    path = dst / "dec_phase.hpp"
    text = path.read_text(encoding="utf-8")
    old_sig = (
        "__aicore__ inline void DecPhaseBody(GM_ADDR mPrimeOut, GM_ADDR dkPke, "
        "GM_ADDR cIn, GM_ADDR decWs)"
    )
    new_sig = (
        "__aicore__ inline void DecPhaseBody(GM_ADDR mPrimeOut, GM_ADDR dkPke, "
        "GM_ADDR cIn, GM_ADDR decWs, bool active)"
    )
    if old_sig not in text:
        raise SystemExit(f"DecPhaseBody sig not found in {path}")
    text = text.replace(old_sig, new_sig, 1)

    # Gate prep: if (!isAic && subIdx == 0) → if (active && !isAic && subIdx == 0)
    text = text.replace(
        "    // Segment0: AIV0 prep；SyncAll 在 CrossCore Wait 环外\n"
        "    if (!isAic && subIdx == 0) {",
        "    // Segment0: AIV0 prep（仅 active）；SyncAll 全体到达（含 inactive）\n"
        "    if (active && !isAic && subIdx == 0) {",
        1,
    )

    # After SyncAll, wrap CrossCore body with if (active)
    marker = "    AscendC::SyncAll();\n\n    if (isAic) {"
    if marker not in text:
        raise SystemExit(f"post-SyncAll AIC branch not found in {path}")
    # Find the SyncAll after prep and wrap remaining body
    idx = text.find(marker)
    # Find closing of function before "} // namespace"
    end_fn = text.rfind("\n}\n\n} // namespace dp07_dec")
    if end_fn < 0:
        end_fn = text.rfind("\n}\n\n} // namespace")
    if end_fn < 0:
        raise SystemExit(f"cannot find DecPhaseBody end in {path}")
    body = text[idx + len("    AscendC::SyncAll();\n\n") : end_fn]
    # Indent body one more level and wrap
    indented = "\n".join(("    " + ln if ln.strip() else ln) for ln in body.splitlines())
    new_mid = (
        "    AscendC::SyncAll();\n\n"
        "    // CrossCore NTT/INTT：仅 active AIC 组执行；inactive 跳过但仍已过 SyncAll\n"
        "    if (active) {\n"
        f"{indented}\n"
        "    }"
    )
    text = text[:idx] + new_mid + text[end_fn:]
    path.write_text(text, encoding="utf-8")


def patch_enc_compute(dst: Path) -> None:
    path = dst / "enc_compute_phase.hpp"
    text = path.read_text(encoding="utf-8")
    old = (
        "__aicore__ inline void EncComputePhaseBody(GM_ADDR c_out, GM_ADDR y_in, GM_ADDR a_hat, "
        "GM_ADDR t_pub,\n"
        "                                        GM_ADDR gammas, GM_ADDR e1, GM_ADDR e2, GM_ADDR m,\n"
        "                                        GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch,\n"
        "                                        TilingData tiling)"
    )
    new = (
        "__aicore__ inline void EncComputePhaseBody(GM_ADDR c_out, GM_ADDR y_in, GM_ADDR a_hat, "
        "GM_ADDR t_pub,\n"
        "                                        GM_ADDR gammas, GM_ADDR e1, GM_ADDR e2, GM_ADDR m,\n"
        "                                        GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch,\n"
        "                                        TilingData tiling, bool active)"
    )
    if old not in text:
        # try single-line variants / whitespace flex
        m = re.search(
            r"__aicore__ inline void EncComputePhaseBody\([^;]*?TilingData tiling\)",
            text,
            re.S,
        )
        if not m:
            raise SystemExit(f"EncComputePhaseBody sig not found in {path}")
        text = text[: m.start()] + m.group(0).replace(
            "TilingData tiling)", "TilingData tiling, bool active)"
        ) + text[m.end() :]
    else:
        text = text.replace(old, new, 1)

    replacements = [
        (
            "    // -------- Phase NTT(y)→ŷ --------\n"
            "    enc_mmad_phase::RunCannNttPhase(sHat, y_in, ws_ntt, tiling);\n"
            "    AscendC::SyncAll();",
            "    // -------- Phase NTT(y)→ŷ（工作 active；SyncAll 全体）--------\n"
            "    if (active) {\n"
            "        enc_mmad_phase::RunCannNttPhase(sHat, y_in, ws_ntt, tiling);\n"
            "    }\n"
            "    AscendC::SyncAll();",
        ),
        (
            "    // -------- Phase Matvec + Dot（仅 AIV0）--------\n"
            "    if (!AIC && subBlockID == 0) {",
            "    // -------- Phase Matvec + Dot（仅 active AIV0）--------\n"
            "    if (active && !AIC && subBlockID == 0) {",
        ),
        (
            "    // -------- Phase INTT(û)→u --------\n"
            "    enc_mmad_phase::RunCannNttPhase(uOut, uHat, ws_intt, tiling);\n"
            "    AscendC::SyncAll();",
            "    // -------- Phase INTT(û)→u --------\n"
            "    if (active) {\n"
            "        enc_mmad_phase::RunCannNttPhase(uOut, uHat, ws_intt, tiling);\n"
            "    }\n"
            "    AscendC::SyncAll();",
        ),
        (
            "    // -------- Phase pad v̂ --------\n"
            "    if (!AIC && subBlockID == 0) {",
            "    // -------- Phase pad v̂ --------\n"
            "    if (active && !AIC && subBlockID == 0) {",
        ),
        (
            "    // -------- Phase INTT(v̂ pad)→vInttDst（src/dst 分离）--------\n"
            "    enc_mmad_phase::RunCannNttPhase(vInttDst, vPad, ws_intt, tiling);\n"
            "    AscendC::SyncAll();",
            "    // -------- Phase INTT(v̂ pad)→vInttDst（src/dst 分离）--------\n"
            "    if (active) {\n"
            "        enc_mmad_phase::RunCannNttPhase(vInttDst, vPad, ws_intt, tiling);\n"
            "    }\n"
            "    AscendC::SyncAll();",
        ),
        (
            "    // -------- Phase 取 poly0 + 加噪 + Pack --------\n"
            "    if (!AIC && subBlockID == 0) {",
            "    // -------- Phase 取 poly0 + 加噪 + Pack --------\n"
            "    if (active && !AIC && subBlockID == 0) {",
        ),
    ]
    for a, b in replacements:
        if a not in text:
            raise SystemExit(f"enc_compute patch miss:\n{a[:80]}...")
        text = text.replace(a, b, 1)
    path.write_text(text, encoding="utf-8")


def write_main(dst: Path, case: dict) -> None:
    k = case["k"]
    c = case["c"]
    dk = case["dk"]
    text = f'''/**
 * T23 cube multi-inst Host：MULTI_INST=N → blockDim=N（AIC）；每 AIC 一份 Decaps。
 * {case["label"]} · cube-ntt · packed dk|c → packed K。
 */
#include "data_utils.h"
#include "tiling.h"
#include "dec_inc/dec_tiling.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_dp07_decaps_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void dp07_decaps_fused_1(GM_ADDR K_out, GM_ADDR c_prime, GM_ADDR dk_kem, GM_ADDR c_in,
                                    GM_ADDR m_prime, GM_ADDR k_prime, GM_ADDR dec_ws, GM_ADDR a_hat,
                                    GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR rho,
                                    GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR ws_ntt,
                                    GM_ADDR ws_intt, GM_ADDR scratch, int32_t k, int32_t n,
                                    int32_t q, int32_t nonce0, TilingData tiling, uint32_t nInst,
                                    uint32_t wsNttBytes);
#endif

static int g_hostLaunchCount = 0;

static void ResolveNttSizes(const TilingData *tiling, size_t *srcFileSize, size_t *dstFileSize,
                            size_t *wsFileSize)
{{
    const int32_t maxBenchTile = tiling->q == 3329 ? tiling_one::max_kernel_bench_tile_kyber
                                                   : tiling_one::max_kernel_bench_tile;
    const size_t wsBench =
        tiling->bench < maxBenchTile ? (size_t)tiling->bench : (size_t)maxBenchTile;
    *wsFileSize = tiling_one::WorkspaceSizeForBench(wsBench);
    *srcFileSize = tiling_one::n * sizeof(int32_t) * (size_t)tiling->bench;
    *dstFileSize = *srcFileSize;
}}

namespace {{
constexpr size_t kK = {k};
constexpr size_t kPolyN = 256;
constexpr size_t kDkKemBytes = {dk};
constexpr size_t kCipherBytes = {c};
constexpr size_t kSharedBytes = 32;
constexpr size_t kMsgBytes = 32;
constexpr size_t kRBytes = 32;
constexpr size_t kRhoBytes = 32;
constexpr size_t kVecBytes = kK * kPolyN * sizeof(int32_t);
constexpr size_t kAHatBytes = kK * kK * kPolyN * sizeof(int32_t);
constexpr size_t kPolyBytes = kPolyN * sizeof(int32_t);
constexpr size_t kGammaBytes = (kPolyN / 2) * sizeof(int32_t);
constexpr size_t kScratchBytes = 4 * kVecBytes + 2 * kPolyBytes;
constexpr size_t kDecWsBytes = d09::wssize;
#ifdef ASCENDC_CPU_DEBUG
constexpr size_t kMinAlloc = 1024;
#endif

uint32_t ParseMultiInst()
{{
    const char *e = std::getenv("MULTI_INST");
    if (e == nullptr || e[0] == '\\0') {{
        return 2U;
    }}
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || v == 0UL || v > 32UL) {{
        std::printf("[FATAL] MULTI_INST invalid: %s (want 1..32; cube full-chip ≤20)\\n", e);
        std::exit(9);
    }}
    return static_cast<uint32_t>(v);
}}

#ifdef ASCENDC_CPU_DEBUG
size_t MaxAlloc(size_t n)
{{
    return n > kMinAlloc ? n : kMinAlloc;
}}
#endif
}}  // namespace

/** 装填 Decrypt d09 workspace：ζ/γ/mat；清零业务区（每实例一份）。 */
static bool LoadDecWorkspaceOne(uint8_t *ws)
{{
    using namespace d09;
    size_t got = 0;
    if (!ReadFile("./input/dec_zetas.bin", got, ws + OFF_ZETAS, kZetasBytes) ||
        got != kZetasBytes) {{
        return false;
    }}
    if (!ReadFile("./input/dec_gammas.bin", got, ws + OFF_GAMMAS, kGammasBytes) ||
        got != kGammasBytes) {{
        return false;
    }}
    if (!ReadFile("./input/dec_mat_a.bin", got, ws + OFF_MAT_A, kMatABytes)) {{
        return false;
    }}
    if (!ReadFile("./input/dec_mat_b.bin", got, ws + OFF_MAT_B, kMatBBytes)) {{
        return false;
    }}
    std::memset(ws + OFF_S_HAT, 0, kSHatBytes);
    std::memset(ws + OFF_U, 0, kUBytes);
    std::memset(ws + OFF_V, 0, kVBytes);
    std::memset(ws + OFF_U_HAT, 0, kUHatBytes);
    std::memset(ws + OFF_W_HAT, 0, kWHatBytes);
    std::memset(ws + OFF_W, 0, kWBytes);
    std::memset(ws + OFF_M, 0, kMBytes);
    std::memset(ws + OFF_MAT_C_NTT, 0, kMatCBytes);
    std::memset(ws + OFF_MAT_C_INTT, 0, kMatCBytes);
    auto *tr = reinterpret_cast<uint32_t *>(ws + OFF_TRACE);
    std::memset(tr, 0, kTraceBytes);
    tr[SLOT_HOST_PRE] = MAGIC_HOST_PRE;
    return true;
}}

static bool HostLoadPacked(uint8_t *dk, uint8_t *c, uint8_t *wsNtt, uint8_t *wsIntt,
                           uint8_t *gammas, uint8_t *decWs, size_t matMFileSize, size_t gammaBytes,
                           size_t wsFileSize, uint32_t nInst)
{{
    size_t dkNeed = kDkKemBytes * nInst;
    size_t cNeed = kCipherBytes * nInst;
    size_t dkR = dkNeed, cR = cNeed, gR = gammaBytes;
    if (!ReadFile("./input/dk_kem.bin", dkR, dk, dkNeed) || dkR != dkNeed) {{
        std::printf("[cube-mi-dec] need input/dk_kem.bin (%zu B packed)\\n", dkNeed);
        return false;
    }}
    if (!ReadFile("./input/c.bin", cR, c, cNeed) || cR != cNeed) {{
        std::printf("[cube-mi-dec] need input/c.bin (%zu B packed)\\n", cNeed);
        return false;
    }}
    if (!ReadFile("./input/gammas.bin", gR, gammas, gammaBytes) || gR != gammaBytes) {{
        std::printf("[cube-mi-dec] need input/gammas.bin\\n");
        return false;
    }}
    // 一份 M4 复制到每个实例的 NTT/INTT ws 槽
    uint8_t *m4 = (uint8_t *)std::malloc(matMFileSize);
    if (m4 == nullptr) {{
        return false;
    }}
    size_t nttR = matMFileSize, inttR = matMFileSize;
    if (!ReadFile("./input/M4_ntt.bin", nttR, m4, matMFileSize) || nttR != matMFileSize) {{
        std::free(m4);
        return false;
    }}
    for (uint32_t i = 0; i < nInst; ++i) {{
        std::memcpy(wsNtt + static_cast<size_t>(i) * wsFileSize, m4, matMFileSize);
        if (wsFileSize > matMFileSize) {{
            std::memset(wsNtt + static_cast<size_t>(i) * wsFileSize + matMFileSize, 0,
                        wsFileSize - matMFileSize);
        }}
    }}
    if (!ReadFile("./input/M4_intt.bin", inttR, m4, matMFileSize) || inttR != matMFileSize) {{
        std::free(m4);
        return false;
    }}
    for (uint32_t i = 0; i < nInst; ++i) {{
        std::memcpy(wsIntt + static_cast<size_t>(i) * wsFileSize, m4, matMFileSize);
        if (wsFileSize > matMFileSize) {{
            std::memset(wsIntt + static_cast<size_t>(i) * wsFileSize + matMFileSize, 0,
                        wsFileSize - matMFileSize);
        }}
    }}
    std::free(m4);
    for (uint32_t i = 0; i < nInst; ++i) {{
        if (!LoadDecWorkspaceOne(decWs + static_cast<size_t>(i) * kDecWsBytes)) {{
            std::printf("[cube-mi-dec] LoadDecWorkspace failed i=%u\\n", i);
            return false;
        }}
    }}
    return true;
}}

int32_t main(int32_t argc, char *argv[])
{{
    (void)argc;
    (void)argv;
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 Decaps per AIC; cube-ntt)\\n", nInst, blockDim);

    size_t tilingSize = 64;
    static_assert(sizeof(TilingData) <= 64, "");
    size_t matMFileSize = tiling_one::n * tiling_one::n * 4;

    constexpr int32_t kMatvecK = {k};
    constexpr int32_t kMatvecN = 256;
    constexpr int32_t kMatvecQ = 3329;
    constexpr int32_t kPrepNonce0 = 0;

#ifdef ASCENDC_CPU_DEBUG
    uint8_t *tiling_data = (uint8_t *)AscendC::GmAlloc(tilingSize);
    ReadFile("./input/tiling.bin", tilingSize, tiling_data, tilingSize);
    if (tilingSize != sizeof(TilingData)) {{
        return 8;
    }}
    TilingData *tiling = (TilingData *)tiling_data;

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != kVecBytes) {{
        std::printf("[cube-mi-dec] FATAL size mismatch src=%zu want=%zu\\n", srcFileSize, kVecBytes);
        return 7;
    }}
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    auto allocN = [](size_t per, uint32_t n) -> uint8_t * {{
        return (uint8_t *)AscendC::GmAlloc(MaxAlloc(per * n));
    }};
    uint8_t *K = allocN(kSharedBytes, nInst);
    uint8_t *cPrime = allocN(kCipherBytes, nInst);
    uint8_t *dk = allocN(kDkKemBytes, nInst);
    uint8_t *cIn = allocN(kCipherBytes, nInst);
    uint8_t *mPrime = allocN(kMsgBytes, nInst);
    uint8_t *kPrime = allocN(kSharedBytes, nInst);
    uint8_t *decWs = allocN(kDecWsBytes, nInst);
    uint8_t *aHat = allocN(kAHatBytes, nInst);
    uint8_t *y = allocN(kVecBytes, nInst);
    uint8_t *e1 = allocN(kVecBytes, nInst);
    uint8_t *e2 = allocN(kPolyBytes, nInst);
    uint8_t *rho = allocN(kRhoBytes, nInst);
    uint8_t *r = allocN(kRBytes, nInst);
    uint8_t *tPub = allocN(kVecBytes, nInst);
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(MaxAlloc(kGammaBytes));
    uint8_t *wsNtt = allocN(wsFileSize, nInst);
    uint8_t *wsIntt = allocN(wsFileSize, nInst);
    uint8_t *scratch = allocN(kScratchBytes, nInst);

    std::memset(K, 0, kSharedBytes * nInst);
    std::memset(cPrime, 0, kCipherBytes * nInst);
    std::memset(mPrime, 0, kMsgBytes * nInst);
    std::memset(kPrime, 0, kSharedBytes * nInst);
    std::memset(aHat, 0, kAHatBytes * nInst);
    std::memset(y, 0, kVecBytes * nInst);
    std::memset(e1, 0, kVecBytes * nInst);
    std::memset(e2, 0, kPolyBytes * nInst);
    std::memset(rho, 0, kRhoBytes * nInst);
    std::memset(r, 0, kRBytes * nInst);
    std::memset(tPub, 0, kVecBytes * nInst);
    std::memset(scratch, 0, kScratchBytes * nInst);

    if (!HostLoadPacked(dk, cIn, wsNtt, wsIntt, gammas, decWs, matMFileSize, kGammaBytes, wsFileSize,
                        nInst)) {{
        return 11;
    }}

    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(dp07_decaps_fused_1, blockDim, K, cPrime, dk, cIn, mPrime, kPrime, decWs, aHat, y,
                e1, e2, rho, r, tPub, gammas, wsNtt, wsIntt, scratch, kMatvecK, kMatvecN, kMatvecQ,
                kPrepNonce0, *tiling, nInst, wsNttBytes);
    ++g_hostLaunchCount;

    if (!WriteFile("./output/K.bin", K, kSharedBytes * nInst)) {{
        return 54;
    }}
    (void)WriteFile("./output/c_prime.bin", cPrime, kCipherBytes * nInst);

    AscendC::GmFree((void *)K);
    AscendC::GmFree((void *)cPrime);
    AscendC::GmFree((void *)dk);
    AscendC::GmFree((void *)cIn);
    AscendC::GmFree((void *)mPrime);
    AscendC::GmFree((void *)kPrime);
    AscendC::GmFree((void *)decWs);
    AscendC::GmFree((void *)aHat);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)rho);
    AscendC::GmFree((void *)r);
    AscendC::GmFree((void *)tPub);
    AscendC::GmFree((void *)gammas);
    AscendC::GmFree((void *)wsNtt);
    AscendC::GmFree((void *)wsIntt);
    AscendC::GmFree((void *)scratch);
    AscendC::GmFree((void *)tiling_data);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    if (const char *envDev = std::getenv("ASCEND_DEVICE_ID")) {{
        deviceId = static_cast<int32_t>(std::atoi(envDev));
    }}
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    TilingData *tiling = nullptr;
    CHECK_ACL(aclrtMallocHost((void **)(&tiling), tilingSize));
    ReadFile("./input/tiling.bin", tilingSize, tiling, tilingSize);

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != kVecBytes) {{
        return 7;
    }}
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    uint8_t *kHost = nullptr, *cPrimeHost = nullptr, *dkHost = nullptr, *cHost = nullptr;
    uint8_t *wsNttHost = nullptr, *wsInttHost = nullptr, *gammaHost = nullptr, *decWsHost = nullptr;
    uint8_t *kDev = nullptr, *cPrimeDev = nullptr, *dkDev = nullptr, *cDev = nullptr;
    uint8_t *mPrimeDev = nullptr, *kPrimeDev = nullptr, *decWsDev = nullptr;
    uint8_t *aHatDev = nullptr, *yDev = nullptr, *e1Dev = nullptr, *e2Dev = nullptr;
    uint8_t *wsNttDev = nullptr, *wsInttDev = nullptr, *scratchDev = nullptr;
    uint8_t *tPubDev = nullptr, *gammaDev = nullptr, *rDev = nullptr, *rhoDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&kHost), kSharedBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&cPrimeHost), kCipherBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&dkHost), kDkKemBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&cHost), kCipherBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsInttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), kGammaBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&decWsHost), kDecWsBytes * nInst));

    CHECK_ACL(aclrtMalloc((void **)&kDev, kSharedBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cPrimeDev, kCipherBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&dkDev, kDkKemBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&cDev, kCipherBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mPrimeDev, kMsgBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&kPrimeDev, kSharedBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&decWsDev, kDecWsBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsNttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsInttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&gammaDev, kGammaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tPubDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rDev, kRBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rhoDev, kRhoBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&aHatDev, kAHatBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&yDev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e1Dev, kVecBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e2Dev, kPolyBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&scratchDev, kScratchBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));

    if (!HostLoadPacked(dkHost, cHost, wsNttHost, wsInttHost, gammaHost, decWsHost, matMFileSize,
                        kGammaBytes, wsFileSize, nInst)) {{
        return 11;
    }}

    CHECK_ACL(aclrtMemcpy(dkDev, kDkKemBytes * nInst, dkHost, kDkKemBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(cDev, kCipherBytes * nInst, cHost, kCipherBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, kGammaBytes, gammaHost, kGammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize * nInst, wsNttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsInttDev, wsFileSize * nInst, wsInttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(decWsDev, kDecWsBytes * nInst, decWsHost, kDecWsBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes * nInst, 0, kRhoBytes * nInst));
    CHECK_ACL(aclrtMemset(rDev, kRBytes * nInst, 0, kRBytes * nInst));
    CHECK_ACL(aclrtMemset(tPubDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(kDev, kSharedBytes * nInst, 0, kSharedBytes * nInst));
    CHECK_ACL(aclrtMemset(mPrimeDev, kMsgBytes * nInst, 0, kMsgBytes * nInst));
    CHECK_ACL(aclrtMemset(kPrimeDev, kSharedBytes * nInst, 0, kSharedBytes * nInst));
    CHECK_ACL(aclrtMemset(cPrimeDev, kCipherBytes * nInst, 0, kCipherBytes * nInst));
    CHECK_ACL(aclrtMemset(e1Dev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(e2Dev, kPolyBytes * nInst, 0, kPolyBytes * nInst));
    CHECK_ACL(aclrtMemset(aHatDev, kAHatBytes * nInst, 0, kAHatBytes * nInst));
    CHECK_ACL(aclrtMemset(yDev, kVecBytes * nInst, 0, kVecBytes * nInst));
    CHECK_ACL(aclrtMemset(scratchDev, kScratchBytes * nInst, 0, kScratchBytes * nInst));

    ACLRT_LAUNCH_KERNEL(dp07_decaps_fused_1)
    (blockDim, stream, kDev, cPrimeDev, dkDev, cDev, mPrimeDev, kPrimeDev, decWsDev, aHatDev, yDev,
     e1Dev, e2Dev, rhoDev, rDev, tPubDev, gammaDev, wsNttDev, wsInttDev, scratchDev, kMatvecK,
     kMatvecN, kMatvecQ, kPrepNonce0, tiling, nInst, wsNttBytes);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(kHost, kSharedBytes * nInst, kDev, kSharedBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(cPrimeHost, kCipherBytes * nInst, cPrimeDev, kCipherBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteFile("./output/K.bin", kHost, kSharedBytes * nInst)) {{
        return 54;
    }}
    (void)WriteFile("./output/c_prime.bin", cPrimeHost, kCipherBytes * nInst);

    CHECK_ACL(aclrtFree(aHatDev));
    CHECK_ACL(aclrtFree(yDev));
    CHECK_ACL(aclrtFree(e1Dev));
    CHECK_ACL(aclrtFree(e2Dev));
    CHECK_ACL(aclrtFree(cPrimeDev));
    CHECK_ACL(aclrtFree(kDev));
    CHECK_ACL(aclrtFree(dkDev));
    CHECK_ACL(aclrtFree(cDev));
    CHECK_ACL(aclrtFree(mPrimeDev));
    CHECK_ACL(aclrtFree(kPrimeDev));
    CHECK_ACL(aclrtFree(decWsDev));
    CHECK_ACL(aclrtFree(wsNttDev));
    CHECK_ACL(aclrtFree(wsInttDev));
    CHECK_ACL(aclrtFree(scratchDev));
    CHECK_ACL(aclrtFree(tPubDev));
    CHECK_ACL(aclrtFree(gammaDev));
    CHECK_ACL(aclrtFree(rDev));
    CHECK_ACL(aclrtFree(rhoDev));
    CHECK_ACL(aclrtFreeHost(kHost));
    CHECK_ACL(aclrtFreeHost(cPrimeHost));
    CHECK_ACL(aclrtFreeHost(dkHost));
    CHECK_ACL(aclrtFreeHost(cHost));
    CHECK_ACL(aclrtFreeHost(wsNttHost));
    CHECK_ACL(aclrtFreeHost(wsInttHost));
    CHECK_ACL(aclrtFreeHost(gammaHost));
    CHECK_ACL(aclrtFreeHost(decWsHost));
    CHECK_ACL(aclrtFreeHost(tiling));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    if (g_hostLaunchCount != 1) {{
        std::printf("[cube-mi-dec] FATAL launch_count=%d\\n", g_hostLaunchCount);
        return 99;
    }}
    std::printf("[cube-mi-dec] OK launch=1 MULTI_INST=%u\\n", nInst);
    return 0;
}}
'''
    (dst / "main.cpp").write_text(text, encoding="utf-8")


def write_gen_data(dst: Path, case: dict) -> None:
    text = f'''#!/usr/bin/env python3
# coding=utf-8
"""cube multi-inst Decaps gen_data：N 份 (dk|c) + 共享 LUT；每实例 golden_K≡liboqs。"""
from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

import numpy as np

_SCRIPT = Path(__file__).resolve().parent
_CASE = _SCRIPT.parent
_REPO = _CASE.parents[1]

sys.path.insert(0, str(_SCRIPT))
sys.path.insert(0, str(_REPO / "library" / "shared" / "f203_kem_ref"))
sys.path.insert(0, str(_REPO / "scripts"))

import ntt_kyber  # noqa: E402
import gen_inverse_matrix as inv  # noqa: E402

K = {case["k"]}
PARAM = "{case["param"]}"
DK = {case["dk"]}
C = {case["c"]}
K_BYTES = 32
MULTI_INST = int(os.environ.get("MULTI_INST", "2"))
BASE_SEED = int(os.environ.get("SEED_D", "20260619"))
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "{case["bench"]}"))
q = int(os.environ.get("NTT_Q", "3329"))
ZETA = 17


def barrett_params(modulus: int):
    b_k = 0
    temp_q = int(modulus)
    while temp_q > 0:
        temp_q >>= 1
        b_k += 1
    b_mu = (1 << (2 * b_k)) // int(modulus)
    return b_k, b_mu


def pack_m4_from_dense(m: np.ndarray) -> np.ndarray:
    m = m.astype(np.int32)
    m0 = ((m >> 0) & 0x7F).astype(np.int8).reshape(-1)
    m1 = ((m >> 7) & 0x7F).astype(np.int8).reshape(-1)
    m2 = ((m >> 14) & 0x7F).astype(np.int8).reshape(-1)
    m3 = ((m >> 21) & 0x7F).astype(np.int8).reshape(-1)
    return np.concatenate((m0, m1, m2, m3), dtype=np.int8)


def bitrev7(i: int) -> int:
    r = 0
    for b in range(7):
        r = (r << 1) | ((i >> b) & 1)
    return r


def gen_gammas() -> np.ndarray:
    out = np.zeros(n // 2, dtype=np.int32)
    for i in range(n // 2):
        out[i] = pow(ZETA, 2 * bitrev7(i) + 1, q)
    return out


def _one_fixture(seed_d: int, fix: Path) -> tuple[bytes, bytes, bytes]:
    fix.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            sys.executable,
            str(_REPO / "scripts" / "liboqs_kem_fixture.py"),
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
        raise SystemExit(f"[AD-P] fixture K_decaps != K seed={{seed_d}}")
    if len(dk) != DK or len(c) != C or len(k) != K_BYTES:
        raise SystemExit(
            f"bad sizes seed={{seed_d}} dk={{len(dk)}} c={{len(c)}} K={{len(k)}} "
            f"want dk={{DK}} c={{C}} K={{K_BYTES}}"
        )
    return dk, c, k


def main() -> int:
    if MULTI_INST < 1 or MULTI_INST > 32:
        raise SystemExit(f"MULTI_INST out of range: {{MULTI_INST}}")
    if bench != K:
        raise SystemExit(f"NTT_BENCH must be {{K}}, got {{bench}}")

    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    # Shared LUT（Encrypt + Decrypt）
    b_k, b_mu = barrett_params(q)
    r28 = (1 << 28) % int(q)
    np.array([n, bench, q, b_k, b_mu, r28], dtype=np.int32).tofile(inp / "tiling.bin")
    ntt_kyber.M = ntt_kyber.kyber_ntt_matrix(n=n, q=q)
    pack_m4_from_dense(ntt_kyber.M).tofile(inp / "M4_ntt.bin")
    pack_m4_from_dense(inv.build_mlkem_inverse_matrix_int32()).tofile(inp / "M4_intt.bin")
    gen_gammas().tofile(inp / "gammas.bin")
    zetas = [pow(ZETA, bitrev7(i), q) for i in range(n // 2)]
    np.asarray(zetas, dtype=np.int32).tofile(inp / "dec_zetas.bin")
    gen_gammas().tofile(inp / "dec_gammas.bin")
    rng = np.random.default_rng(BASE_SEED + 17)
    rng.integers(-8, 9, size=(16, 32), dtype=np.int8).tofile(inp / "dec_mat_a.bin")
    rng.integers(-8, 9, size=(32, 32), dtype=np.int8).tofile(inp / "dec_mat_b.bin")

    dk_all = bytearray()
    c_all = bytearray()
    k_all = bytearray()
    seeds: list[int] = []
    for i in range(MULTI_INST):
        seed_d = BASE_SEED + i
        seeds.append(seed_d)
        fix = inp / "liboqs_fixture" / f"i{{i}}"
        dk, c, k = _one_fixture(seed_d, fix)
        dk_all.extend(dk)
        c_all.extend(c)
        k_all.extend(k)

    (inp / "dk_kem.bin").write_bytes(bytes(dk_all))
    (inp / "c.bin").write_bytes(bytes(c_all))
    (out / "golden_K.bin").write_bytes(bytes(k_all))
    (out / "meta.txt").write_text(
        f"MULTI_INST={{MULTI_INST}}\\nBASE_SEED={{BASE_SEED}}\\nseeds={{seeds}}\\nPARAM={{PARAM}}\\n",
        encoding="utf-8",
    )
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref Decaps MULTI_INST={{MULTI_INST}} PARAM={{PARAM}} BASE_SEED={{BASE_SEED}}\\n",
        encoding="utf-8",
    )
    print(
        f"[cube-mi-dec] MULTI_INST={{MULTI_INST}} PARAM={{PARAM}} seeds={{seeds}} "
        f"packed dk={{DK}}*N c={{C}}*N"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
'''
    (dst / "scripts" / "gen_data.py").write_text(text, encoding="utf-8")


def write_verify(dst: Path) -> None:
    text = '''#!/usr/bin/env python3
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
'''
    (dst / "scripts" / "verify_result.py").write_text(text, encoding="utf-8")


def write_run_sh(dst: Path, case: dict) -> None:
    name = case["dst"]
    text = f'''#!/bin/bash
# {name}：cube-ntt MIX 多实例（每 AIC 一实例；满卡≤20） KEM.Decaps（T23）
#
#   MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
#   SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
#   MULTI_INST=20 bash run.sh -r npu -v Ascend910B3
set -euo pipefail
CURRENT_DIR=$(
    cd "$(dirname "${{BASH_SOURCE:-$0}}")"
    pwd
)
_ORIG_ARGS=("$@")
REPO_ROOT="$(cd "${{CURRENT_DIR}}/../.." && pwd)"

BUILD_TYPE="Debug"
INSTALL_PREFIX="${{CURRENT_DIR}}/out"
SOC_VERSION="Ascend910B4"
RUN_MODE="cpu"
export MULTI_INST="${{MULTI_INST:-2}}"

SHORT=r:,v:,i:,b:,p:
LONG=run-mode:,soc-version:,install-path:,build-type:,install-prefix:
OPTS=$(getopt -a --options $SHORT --longoptions $LONG -- "$@")
eval set -- "$OPTS"

while :; do
    case "$1" in
    -r | --run-mode) RUN_MODE="$2"; shift 2 ;;
    -v | --soc-version) SOC_VERSION="$2"; shift 2 ;;
    -i | --install-path) ASCEND_INSTALL_PATH="$2"; shift 2 ;;
    -b | --build-type) BUILD_TYPE="$2"; shift 2 ;;
    -p | --install-prefix) INSTALL_PREFIX="$2"; shift 2 ;;
    --) shift; break ;;
    *) echo "[ERROR] Unexpected option: $1"; exit 1 ;;
    esac
done

# shellcheck source=/dev/null
source "${{REPO_ROOT}}/scripts/runtime_env.sh"
export ASCENDC_CASE_SUPPORTS_NPU=1
runtime_env_dispatch "${{BASH_SOURCE[0]}}" "${{_ORIG_ARGS[@]}}"

set +e
# shellcheck source=/dev/null
source "${{REPO_ROOT}}/scripts/env.sh"
_env_rc=$?
set -e
if [ "${{_env_rc}}" -ne 0 ]; then
    echo "[ERROR] source ${{REPO_ROOT}}/scripts/env.sh failed (rc=${{_env_rc}})" >&2
    exit 1
fi
if [ -n "${{ASCEND_INSTALL_PATH:-}}" ]; then
    _ASCEND_INSTALL_PATH="${{ASCEND_INSTALL_PATH}}"
elif [ -n "${{CANN_HOME:-}}" ] && [ -d "${{CANN_HOME}}" ]; then
    _ASCEND_INSTALL_PATH="${{CANN_HOME}}"
elif [ -n "${{ASCEND_HOME_PATH:-}}" ] && [ -d "${{ASCEND_HOME_PATH}}" ]; then
    _ASCEND_INSTALL_PATH="${{ASCEND_HOME_PATH}}"
else
    echo "[ERROR] CANN_HOME / ASCEND_HOME_PATH 未设置；请检查 scripts/env.sh" >&2
    exit 1
fi
if ! command -v ccec >/dev/null 2>&1; then
    echo "[ERROR] 未找到 ccec。CANN_HOME=${{CANN_HOME:-}} install=${{_ASCEND_INSTALL_PATH}}" >&2
    exit 1
fi

export ASCEND_TOOLKIT_HOME="${{_ASCEND_INSTALL_PATH}}"
export ASCEND_HOME_PATH="${{_ASCEND_INSTALL_PATH}}"
export ASCEND_CANN_PACKAGE_PATH="${{_ASCEND_INSTALL_PATH}}"

if [ "${{RUN_MODE}}" = "npu" ]; then
    # shellcheck source=/dev/null
    source "${{REPO_ROOT}}/scripts/npu_device_map.sh"
    npu_device_map_apply "${{CURRENT_DIR}}"
elif [ "${{RUN_MODE}}" = "sim" ]; then
    export ASCEND_DEVICE_ID=0
fi
echo "SOC=${{SOC_VERSION}} RUN_MODE=${{RUN_MODE}} MULTI_INST=${{MULTI_INST}} CANN=${{_ASCEND_INSTALL_PATH}} DEVICE=${{ASCEND_DEVICE_ID:-n/a}}"

if [ "${{RUN_MODE}}" = "sim" ]; then
    export LD_LIBRARY_PATH=${{_ASCEND_INSTALL_PATH}}/tools/simulator/${{SOC_VERSION}}/lib:$LD_LIBRARY_PATH
elif [ "${{RUN_MODE}}" = "cpu" ]; then
    export LD_LIBRARY_PATH=${{_ASCEND_INSTALL_PATH}}/tools/tikicpulib/lib:${{_ASCEND_INSTALL_PATH}}/tools/tikicpulib/lib/${{SOC_VERSION}}:${{_ASCEND_INSTALL_PATH}}/tools/simulator/${{SOC_VERSION}}/lib:$LD_LIBRARY_PATH
elif [ "${{RUN_MODE}}" = "npu" ]; then
    export LD_LIBRARY_PATH=${{_ASCEND_INSTALL_PATH}}/lib64:$LD_LIBRARY_PATH
fi

set -e
SKIP_BUILD="${{SKIP_BUILD:-0}}"
RUN_ROUNDS="${{RUN_ROUNDS:-1}}"
GEN_DATA_EACH_ROUND="${{GEN_DATA_EACH_ROUND:-0}}"
BIN_NAME="ascendc_kernels_bbit"

if [ "${{SKIP_BUILD}}" = "1" ] && [ -x "./${{BIN_NAME}}" ] && [ -x "./out/bin/${{BIN_NAME}}" ]; then
    echo "[build] SKIP_BUILD=1 reuse ./${{BIN_NAME}}"
else
    rm -rf build out
    mkdir -p build
    cmake -B build \\
        -DRUN_MODE=${{RUN_MODE}} \\
        -DSOC_VERSION=${{SOC_VERSION}} \\
        -DCMAKE_BUILD_TYPE=${{BUILD_TYPE}} \\
        -DCMAKE_INSTALL_PREFIX=${{INSTALL_PREFIX}} \\
        -DASCEND_CANN_PACKAGE_PATH=${{_ASCEND_INSTALL_PATH}}
    cmake --build build -j"${{CMAKE_BUILD_JOBS:-2}}"
    cmake --install build
    rm -f "${{BIN_NAME}}"
    cp "./out/bin/${{BIN_NAME}}" ./
fi

export LD_LIBRARY_PATH=$(pwd)/out/lib:$(pwd)/out/lib64:${{_ASCEND_INSTALL_PATH}}/lib64:$LD_LIBRARY_PATH

if [ "${{RUN_MODE}}" = "sim" ]; then
    export KERNEL_COMPUTE_BUDGET_SEC="${{KERNEL_COMPUTE_BUDGET_SEC:-6000}}"
    # shellcheck source=/dev/null
    source "${{REPO_ROOT}}/scripts/sim_env.sh"
    sim_env_export "${{CURRENT_DIR}}" "${{REPO_ROOT}}"
    # shellcheck source=/dev/null
    source "${{REPO_ROOT}}/scripts/camodel_sim_log.sh" "${{CURRENT_DIR}}"
else
    export KERNEL_COMPUTE_BUDGET_SEC="${{KERNEL_COMPUTE_BUDGET_SEC:-1800}}"
fi

_pass=0
for ((_r=1; _r<=RUN_ROUNDS; _r++)); do
    echo "[round] ${{_r}}/${{RUN_ROUNDS}} MULTI_INST=${{MULTI_INST}} SKIP_BUILD=${{SKIP_BUILD}}"
    if [ "${{_r}}" -eq 1 ] || [ "${{GEN_DATA_EACH_ROUND}}" = "1" ]; then
        rm -rf input output
        mkdir -p input output
        python3 "${{CURRENT_DIR}}/scripts/gen_data.py"
    else
        mkdir -p output
        find output -mindepth 1 -maxdepth 1 ! -name 'golden_*' ! -name 'cross_backend.txt' ! -name 'meta.txt' -exec rm -rf {{}} +
    fi
    bash "${{REPO_ROOT}}/scripts/kernel-run-timeout.sh" "./${{BIN_NAME}}"
    _rc=$?
    if [ "${{RUN_MODE}}" = "sim" ]; then
        camodel_sim_collect_stray "${{CURRENT_DIR}}"
    fi
    if [ "${{_rc}}" -ne 0 ]; then
        echo "[FAIL] kernel exit=${{_rc}} (${{RUN_MODE}}) round=${{_r}}" >&2
        exit "${{_rc}}"
    fi
    set +e
    python3 "${{CURRENT_DIR}}/scripts/verify_result.py"
    _vr=$?
    set -e
    if [ "${{_vr}}" -ne 0 ]; then
        echo "[FAIL] multi-inst verify 未过（${{RUN_MODE}}）round=${{_r}}" >&2
        exit "${{_vr}}"
    fi
    _pass=$((_pass + 1))
    echo "[round] ${{_r}}/${{RUN_ROUNDS}} PASS"
done

echo "[SUCCESS] {name} (${{RUN_MODE}}) MULTI_INST=${{MULTI_INST}} rounds=${{_pass}}/${{RUN_ROUNDS}}"
exit 0
'''
    p = dst / "run.sh"
    p.write_text(text, encoding="utf-8")
    p.chmod(0o755)


def write_docs(dst: Path, case: dict) -> None:
    name = case["dst"]
    (dst / "STATUS.md").write_text(
        f'''# STATUS — {name}

| 项 | 值 |
|----|-----|
| 打开项 | **T23** cube 满卡 Decaps |
| 参数 | {case["label"]} · dk={case["dk"]} · c={case["c"]} · K=32 |
| Launch | **1** · `MIX_AIC_1_2` · `blockDim=MULTI_INST` |
| 实例索引 | AIC：`GetBlockIdx()`；AIV：`GetBlockIdx()/2` |
| 默认 | `MULTI_INST=2` |
| 满卡目标 | `MULTI_INST=20` |
| Host CPU | 门禁目标：`MULTI_INST=2`（1024 先跑） |
| SIM | **待测** |
| NPU | **待测** |
| 升 Γ / 改 stable | **否** |

## SyncAll

- `DecPhaseBody` / `EncComputePhaseBody` **内含 SyncAll** → **全体核必须进入**（含 inactive）。
- 业务工作用 `active` 门控；SyncAll 无条件。
- fused 阶段间 SyncAll 亦无条件。禁在任一 SyncAll 前 `return`。

更新：2026-09-29
''',
        encoding="utf-8",
    )
    (dst / "README.md").write_text(
        f'''# {name}

**T23** · {case["label"]} KEM Decaps · **cube-ntt** · 每 **AIC** 一份完整算子实例。

| 项 | 值 |
|----|-----|
| 模型 | `blockDim=N`（AIC 数）+ `GetBlockIdx()` 步进 |
| 满卡 | 910B3 量级 `MULTI_INST≤20` |
| I/O | packed `dk_kem`({case["dk"]}×N) / `c`({case["c"]}×N) → `K`(32×N) |
| 内并行 | 每 AIC 仍 1 Cube + 2 AIV 协作**该份**实例 |

```bash
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
MULTI_INST=20 bash run.sh -r npu -v Ascend910B3
```
''',
        encoding="utf-8",
    )


def main() -> int:
    for case in CASES:
        src = REPO / case["src"]
        dst = REPO / "ascendc-tests" / case["dst"]
        if not src.is_dir():
            raise SystemExit(f"missing src {src}")
        print(f"[scaffold] {src.name} → {dst.name}")
        copy_tree(src, dst)
        cm = dst / "CMakeLists.txt"
        cm.write_text(cm.read_text(encoding="utf-8").replace(
            "${TEST_ROOT}/../../../../../..", "${TEST_ROOT}/../.."), encoding="utf-8")
        write_fused(dst, case)
        patch_dec_phase(dst)
        patch_enc_compute(dst)
        write_main(dst, case)
        write_gen_data(dst, case)
        write_verify(dst)
        write_run_sh(dst, case)
        write_docs(dst, case)
        # drop leftover stable STATUS if overwritten; ok
    print("[scaffold] done")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
