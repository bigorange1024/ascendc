#!/usr/bin/env python3
# coding=utf-8
"""Scaffold T23 cube-ntt multi-inst Encaps probes from stable cube-ntt encaps.

Pattern mirrors probe-f203-cube-multi-inst-kem-keygen:
  MIX_AIC_1_2 · aicIdx · active · SyncAll always · blockDim=nInst · MULTI_INST.
Does NOT modify examples/stable in place.
"""
from __future__ import annotations

import re
import shutil
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]

# (dst_name, src_rel, param, K, ek, c, c1_poly, c2, tag)
SPECS = [
    (
        "probe-f203-cube-multi-inst-kem-encaps",
        "examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k4",
        "1024",
        4,
        1568,
        1568,
        352,
        160,
        "ML-KEM-1024",
    ),
    (
        "probe-f203-cube-multi-inst-kem-encaps-k2",
        "examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k2",
        "512",
        2,
        800,
        768,
        320,
        128,
        "ML-KEM-512",
    ),
    (
        "probe-f203-cube-multi-inst-kem-encaps-k3",
        "examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3",
        "768",
        3,
        1184,
        1088,
        320,
        128,
        "ML-KEM-768",
    ),
]

EXCLUDE_DIRS = {"build", "out", "input", "output", "sim_log", "OPPROF_latest", "__pycache__"}
EXCLUDE_PREFIXES = ("OPPROF_",)
EXCLUDE_SUFFIXES = (".pdf",)
EXCLUDE_NAMES = {"ascendc_kernels_bbit", "stub_reg.log"}


def _should_skip(rel: Path) -> bool:
    parts = rel.parts
    if any(p in EXCLUDE_DIRS for p in parts):
        return True
    if any(p.startswith(EXCLUDE_PREFIXES) for p in parts):
        return True
    if rel.suffix.lower() in EXCLUDE_SUFFIXES:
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


def write_kernel(dst: Path, k: int, ek: int, c: int) -> None:
    """重写 enc_fused_1.cpp：多实例入口 + SyncAll 门禁（与 KeyGen cube multi-inst 同构）。"""
    a_hat = k * k * 256 * 4
    vec = k * 256 * 4  # y / e1 / t_pub
    e2 = 256 * 4
    scratch = 4 * vec + 2 * e2
    content = f'''/**
 * T23 · cube-ntt 多实例 Encaps：blockDim=N → N 个 AIC 各跑 1 份完整 KEM.Encaps。
 * 与 probe-f203-cube-multi-inst-kem-keygen 同构；差异：Encaps I/O（ek|m→c|K）。
 * 禁在 SyncAll 前 return（否则空核早退 → 死锁）。
 */
#include "kernel_operator.h"
#include "tiling.h"
#include "enc_fo_init_phase.hpp"
#include "enc_prep_phase.hpp"
#include "enc_compute_phase.hpp"

namespace {{
constexpr uint32_t kEkBytes = {ek}U;
constexpr uint32_t kCipherBytes = {c}U;
constexpr uint32_t kSharedBytes = 32U;
constexpr uint32_t kMsgBytes = 32U;
constexpr uint32_t kRhoBytes = 32U;
constexpr uint32_t kRBytes = 32U;
constexpr uint32_t kAHatBytes = {a_hat}U;
constexpr uint32_t kVecBytes = {vec}U;   // y / e1 / t_pub
constexpr uint32_t kE2Bytes = {e2}U;
constexpr uint32_t kScratchBytes = {scratch}U;
}}  // namespace

/**
 * 多实例 MIX 融合入口（Encaps 全设备路径）。
 * @param nInst       实例数（与 Host blockDim 一致）
 * @param wsNttBytes  每实例 NTT/INTT workspace 字节（由 Host 按 tiling 解析）
 *
 * per-instance 步进：c/a_hat/y/e1/e2/ek/K/rho/r/t_pub/m/ws_ntt/ws_intt/scratch。
 * 共享：gammas、tiling 常量 k/n/q/nonce0。
 */
extern "C" __global__ __aicore__ void enc_fused_1(
    GM_ADDR c_out, GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out, GM_ADDR e2_out, GM_ADDR ek_kem,
    GM_ADDR K_out, GM_ADDR rho, GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR m,
    GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch, int32_t k, int32_t n, int32_t q,
    int32_t nonce0, TilingData tiling, uint32_t nInst, uint32_t wsNttBytes)
{{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_MIX_AIC_1_2);

    // MIX：AIC 的 GetBlockIdx()=AIC 号；AIV 的 GetBlockIdx()=全局 AIV 号（每 AIC 两个 → /2）
    const bool AIC = AscendC::GetSubBlockNum() == 1;
    const int32_t rawIdx = static_cast<int32_t>(AscendC::GetBlockIdx());
    const int32_t aicIdx = AIC ? rawIdx : (rawIdx / 2);
    const bool active = (aicIdx >= 0 && static_cast<uint32_t>(aicIdx) < nInst);
    const uint32_t u = active ? static_cast<uint32_t>(aicIdx) : 0U;

    GM_ADDR cI = c_out + u * kCipherBytes;
    GM_ADDR aHatI = a_hat + u * kAHatBytes;
    GM_ADDR yI = y_out + u * kVecBytes;
    GM_ADDR e1I = e1_out + u * kVecBytes;
    GM_ADDR e2I = e2_out + u * kE2Bytes;
    GM_ADDR ekI = ek_kem + u * kEkBytes;
    GM_ADDR kI = K_out + u * kSharedBytes;
    GM_ADDR rhoI = rho + u * kRhoBytes;
    GM_ADDR rI = r + u * kRBytes;
    GM_ADDR tPubI = t_pub + u * kVecBytes;
    GM_ADDR mI = m + u * kMsgBytes;
    GM_ADDR wsNttI = ws_ntt + u * wsNttBytes;
    GM_ADDR wsInttI = ws_intt + u * wsNttBytes;
    GM_ADDR scratchI = scratch + u * kScratchBytes;

    const int32_t subBlockID = static_cast<int32_t>(AscendC::GetSubBlockIdx());

    // -------- Phase0：仅 active 且 AIV0 做 FO+Prep；全体仍须到达 SyncAll --------
    if (active && !AIC && subBlockID == 0) {{
        enc_fo_init::EncFoInitPhaseBody(ekI, mI, kI, rhoI, rI, tPubI);
        AscendC::PipeBarrier<PIPE_ALL>();
        EncPrepPhaseBody(aHatI, yI, e1I, e2I, rhoI, rI, k, n, q, nonce0);
        AscendC::PipeBarrier<PIPE_ALL>();
    }}
    // 全体核必须到达（含 inactive）；禁止此前 return
    AscendC::SyncAll();

    // -------- Phase1+：仅 active 跑 compute --------
    if (active) {{
        enc_compute_phase::EncComputePhaseBody(cI, yI, aHatI, tPubI, gammas, e1I, e2I, mI,
                                               wsNttI, wsInttI, scratchI, tiling);
    }}
}}
'''
    (dst / "enc_fused_1.cpp").write_text(content, encoding="utf-8")


def write_main(dst: Path, k: int, ek: int, c: int, c1: int, c2: int, name: str) -> None:
    content = f'''/**
 * T23 cube multi-inst Host：MULTI_INST=N → blockDim=N（AIC）；每 AIC 一份 Encaps。
 * 探针：{name}
 */
#include "data_utils.h"
#include "tiling.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_enc_fused_1.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void enc_fused_1(GM_ADDR c_out, GM_ADDR a_hat, GM_ADDR y_out, GM_ADDR e1_out,
                            GM_ADDR e2_out, GM_ADDR ek_kem, GM_ADDR K_out, GM_ADDR rho,
                            GM_ADDR r, GM_ADDR t_pub, GM_ADDR gammas, GM_ADDR m,
                            GM_ADDR ws_ntt, GM_ADDR ws_intt, GM_ADDR scratch, int32_t k,
                            int32_t n, int32_t q, int32_t nonce0, TilingData tiling,
                            uint32_t nInst, uint32_t wsNttBytes);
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
constexpr int32_t kMatvecK = {k};
constexpr int32_t kMatvecN = 256;
constexpr int32_t kMatvecQ = 3329;
constexpr int32_t kPrepNonce0 = 0;
constexpr size_t kEkKemBytes = {ek};
constexpr size_t kSharedBytes = 32;
constexpr size_t kMsgBytes = 32;
constexpr size_t kRBytes = 32;
constexpr size_t kRhoBytes = 32;
constexpr size_t kC1PolyBytes = {c1};
constexpr size_t kC2Bytes = {c2};
constexpr size_t kCipherBytes = kMatvecK * kC1PolyBytes + kC2Bytes;
constexpr size_t kPrepOutBytes =
    static_cast<size_t>(kMatvecK) * static_cast<size_t>(kMatvecN) * sizeof(int32_t);
constexpr size_t kAHatBytes = static_cast<size_t>(kMatvecK) * static_cast<size_t>(kMatvecK) *
                              static_cast<size_t>(kMatvecN) * sizeof(int32_t);
constexpr size_t kSHatBytes = kPrepOutBytes;
constexpr size_t kTHatBytes = kSHatBytes;
constexpr size_t kVHatBytes = static_cast<size_t>(kMatvecN) * sizeof(int32_t);
constexpr size_t kGammaBytes = (static_cast<size_t>(kMatvecN) / 2U) * sizeof(int32_t);
constexpr size_t kPackUBytes = kSHatBytes;
constexpr size_t kPackVBytes = kVHatBytes;
constexpr size_t kScratchBytes = 4 * kSHatBytes + 2 * kVHatBytes;
#ifdef ASCENDC_CPU_DEBUG
constexpr size_t kMinAlloc = 1024;
#endif

static_assert(kCipherBytes == {c}, "cipher size must match param");

uint32_t ParseMultiInst()
{{
    const char *e = std::getenv("MULTI_INST");
    if (e == nullptr || e[0] == '\\0') {{
        return 2U;
    }}
    char *end = nullptr;
    unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || v == 0UL || v > 20UL) {{
        std::printf("[FATAL] MULTI_INST invalid: %s (want 1..20; cube full-chip ≤20)\\n", e);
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

/** 读 packed ek|m × nInst；共享 LUT ×1；将 M4 复制到每实例 ws 槽。 */
static bool HostLoadPacked(uint8_t *ek, uint8_t *m, uint8_t *wsNtt, uint8_t *wsIntt,
                           uint8_t *gammas, size_t matMFileSize, size_t gammaBytes,
                           size_t wsFileSize, uint32_t nInst)
{{
    size_t ekNeed = kEkKemBytes * nInst;
    size_t mNeed = kMsgBytes * nInst;
    size_t ekR = ekNeed, mR = mNeed, gR = gammaBytes, nttR = matMFileSize, inttR = matMFileSize;
    if (!ReadFile("./input/ek_kem.bin", ekR, ek, ekNeed) || ekR != ekNeed) {{
        std::printf("[cube-mi-enc] need input/ek_kem.bin (%zu B packed)\\n", ekNeed);
        return false;
    }}
    if (!ReadFile("./input/m.bin", mR, m, mNeed) || mR != mNeed) {{
        std::printf("[cube-mi-enc] need input/m.bin (%zu B packed)\\n", mNeed);
        return false;
    }}
    uint8_t *m4n = (uint8_t *)std::malloc(matMFileSize);
    uint8_t *m4i = (uint8_t *)std::malloc(matMFileSize);
    if (m4n == nullptr || m4i == nullptr) {{
        std::free(m4n);
        std::free(m4i);
        return false;
    }}
    if (!ReadFile("./input/M4_ntt.bin", nttR, m4n, matMFileSize) || nttR != matMFileSize) {{
        std::printf("[cube-mi-enc] need input/M4_ntt.bin\\n");
        std::free(m4n);
        std::free(m4i);
        return false;
    }}
    if (!ReadFile("./input/M4_intt.bin", inttR, m4i, matMFileSize) || inttR != matMFileSize) {{
        std::printf("[cube-mi-enc] need input/M4_intt.bin\\n");
        std::free(m4n);
        std::free(m4i);
        return false;
    }}
    for (uint32_t i = 0; i < nInst; ++i) {{
        std::memcpy(wsNtt + static_cast<size_t>(i) * wsFileSize, m4n, matMFileSize);
        std::memcpy(wsIntt + static_cast<size_t>(i) * wsFileSize, m4i, matMFileSize);
        if (wsFileSize > matMFileSize) {{
            std::memset(wsNtt + static_cast<size_t>(i) * wsFileSize + matMFileSize, 0,
                        wsFileSize - matMFileSize);
            std::memset(wsIntt + static_cast<size_t>(i) * wsFileSize + matMFileSize, 0,
                        wsFileSize - matMFileSize);
        }}
    }}
    std::free(m4n);
    std::free(m4i);
    if (!ReadFile("./input/gammas.bin", gR, gammas, gammaBytes) || gR != gammaBytes) {{
        std::printf("[cube-mi-enc] need input/gammas.bin\\n");
        return false;
    }}
    return true;
}}

static bool HostWritePacked(const uint8_t *c, const uint8_t *K, uint32_t nInst)
{{
    if (!WriteFile("./output/c.bin", c, kCipherBytes * nInst)) {{
        return false;
    }}
    if (!WriteFile("./output/K.bin", K, kSharedBytes * nInst)) {{
        return false;
    }}
    return true;
}}

int32_t main(int32_t argc, char *argv[])
{{
    (void)argc;
    (void)argv;
    const uint32_t nInst = ParseMultiInst();
    const uint32_t blockDim = nInst;
    std::printf("[MULTI_INST] N=%u blockDim=%u (1 Encaps per AIC; cube-ntt)\\n", nInst, blockDim);

    size_t tilingSize = 64;
    static_assert(sizeof(TilingData) <= 64, "");
    size_t matMFileSize = tiling_one::n * tiling_one::n * 4;

#ifdef ASCENDC_CPU_DEBUG
    uint8_t *tiling_data = (uint8_t *)AscendC::GmAlloc(tilingSize);
    ReadFile("./input/tiling.bin", tilingSize, tiling_data, tilingSize);
    if (tilingSize != sizeof(TilingData)) {{
        return 8;
    }}
    TilingData *tiling = (TilingData *)tiling_data;

    size_t srcFileSize = 0, dstFileSize = 0, wsFileSize = 0;
    ResolveNttSizes(tiling, &srcFileSize, &dstFileSize, &wsFileSize);
    if (srcFileSize != kPrepOutBytes) {{
        std::printf("[cube-mi-enc] FATAL size mismatch src=%zu prep=%zu\\n", srcFileSize,
                    kPrepOutBytes);
        return 7;
    }}
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    auto allocN = [](size_t per, uint32_t n) -> uint8_t * {{
        return (uint8_t *)AscendC::GmAlloc(MaxAlloc(per * n));
    }};
    uint8_t *cOut = allocN(kCipherBytes, nInst);
    uint8_t *aHat = allocN(kAHatBytes, nInst);
    uint8_t *y = allocN(kPrepOutBytes, nInst);
    uint8_t *e1 = allocN(kPackUBytes, nInst);
    uint8_t *e2 = allocN(kPackVBytes, nInst);
    uint8_t *ek = allocN(kEkKemBytes, nInst);
    uint8_t *K = allocN(kSharedBytes, nInst);
    uint8_t *rho = allocN(kRhoBytes, nInst);
    uint8_t *r = allocN(kRBytes, nInst);
    uint8_t *tPub = allocN(kTHatBytes, nInst);
    uint8_t *gammas = (uint8_t *)AscendC::GmAlloc(MaxAlloc(kGammaBytes));
    uint8_t *m = allocN(kMsgBytes, nInst);
    uint8_t *wsNtt = allocN(wsFileSize, nInst);
    uint8_t *wsIntt = allocN(wsFileSize, nInst);
    uint8_t *scratch = allocN(kScratchBytes, nInst);

    std::memset(cOut, 0, kCipherBytes * nInst);
    std::memset(aHat, 0, kAHatBytes * nInst);
    std::memset(y, 0, kPrepOutBytes * nInst);
    std::memset(e1, 0, kPackUBytes * nInst);
    std::memset(e2, 0, kPackVBytes * nInst);
    std::memset(K, 0, kSharedBytes * nInst);
    std::memset(rho, 0, kRhoBytes * nInst);
    std::memset(r, 0, kRBytes * nInst);
    std::memset(tPub, 0, kTHatBytes * nInst);
    std::memset(scratch, 0, kScratchBytes * nInst);

    if (!HostLoadPacked(ek, m, wsNtt, wsIntt, gammas, matMFileSize, kGammaBytes, wsFileSize,
                        nInst)) {{
        return 11;
    }}

    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(enc_fused_1, blockDim, cOut, aHat, y, e1, e2, ek, K, rho, r, tPub, gammas, m,
                wsNtt, wsIntt, scratch, kMatvecK, kMatvecN, kMatvecQ, kPrepNonce0, *tiling, nInst,
                wsNttBytes);
    ++g_hostLaunchCount;

    if (!HostWritePacked(cOut, K, nInst)) {{
        return 53;
    }}

    AscendC::GmFree((void *)cOut);
    AscendC::GmFree((void *)aHat);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)e1);
    AscendC::GmFree((void *)e2);
    AscendC::GmFree((void *)ek);
    AscendC::GmFree((void *)K);
    AscendC::GmFree((void *)rho);
    AscendC::GmFree((void *)r);
    AscendC::GmFree((void *)tPub);
    AscendC::GmFree((void *)gammas);
    AscendC::GmFree((void *)m);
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
    if (srcFileSize != kPrepOutBytes) {{
        return 7;
    }}
    const uint32_t wsNttBytes = static_cast<uint32_t>(wsFileSize);

    uint8_t *cHost = nullptr, *kHost = nullptr, *ekHost = nullptr, *mHost = nullptr;
    uint8_t *wsNttHost = nullptr, *wsInttHost = nullptr, *gammaHost = nullptr;
    uint8_t *cDev = nullptr, *kDev = nullptr, *ekDev = nullptr, *mDev = nullptr;
    uint8_t *aHatDev = nullptr, *yDev = nullptr, *e1Dev = nullptr, *e2Dev = nullptr;
    uint8_t *rhoDev = nullptr, *rDev = nullptr, *tPubDev = nullptr, *gammaDev = nullptr;
    uint8_t *wsNttDev = nullptr, *wsInttDev = nullptr, *scratchDev = nullptr;

    CHECK_ACL(aclrtMallocHost((void **)(&cHost), kCipherBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&kHost), kSharedBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&ekHost), kEkKemBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&mHost), kMsgBytes * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsNttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&wsInttHost), wsFileSize * nInst));
    CHECK_ACL(aclrtMallocHost((void **)(&gammaHost), kGammaBytes));

    CHECK_ACL(aclrtMalloc((void **)&cDev, kCipherBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&kDev, kSharedBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&ekDev, kEkKemBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&mDev, kMsgBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&aHatDev, kAHatBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&yDev, kPrepOutBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e1Dev, kPackUBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&e2Dev, kPackVBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rhoDev, kRhoBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&rDev, kRBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tPubDev, kTHatBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&gammaDev, kGammaBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsNttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsInttDev, wsFileSize * nInst, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&scratchDev, kScratchBytes * nInst, ACL_MEM_MALLOC_HUGE_FIRST));

    if (!HostLoadPacked(ekHost, mHost, wsNttHost, wsInttHost, gammaHost, matMFileSize, kGammaBytes,
                        wsFileSize, nInst)) {{
        return 11;
    }}

    CHECK_ACL(aclrtMemcpy(ekDev, kEkKemBytes * nInst, ekHost, kEkKemBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mDev, kMsgBytes * nInst, mHost, kMsgBytes * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(gammaDev, kGammaBytes, gammaHost, kGammaBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsNttDev, wsFileSize * nInst, wsNttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsInttDev, wsFileSize * nInst, wsInttHost, wsFileSize * nInst,
                          ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(cDev, kCipherBytes * nInst, 0, kCipherBytes * nInst));
    CHECK_ACL(aclrtMemset(kDev, kSharedBytes * nInst, 0, kSharedBytes * nInst));
    CHECK_ACL(aclrtMemset(aHatDev, kAHatBytes * nInst, 0, kAHatBytes * nInst));
    CHECK_ACL(aclrtMemset(yDev, kPrepOutBytes * nInst, 0, kPrepOutBytes * nInst));
    CHECK_ACL(aclrtMemset(e1Dev, kPackUBytes * nInst, 0, kPackUBytes * nInst));
    CHECK_ACL(aclrtMemset(e2Dev, kPackVBytes * nInst, 0, kPackVBytes * nInst));
    CHECK_ACL(aclrtMemset(rhoDev, kRhoBytes * nInst, 0, kRhoBytes * nInst));
    CHECK_ACL(aclrtMemset(rDev, kRBytes * nInst, 0, kRBytes * nInst));
    CHECK_ACL(aclrtMemset(tPubDev, kTHatBytes * nInst, 0, kTHatBytes * nInst));
    CHECK_ACL(aclrtMemset(scratchDev, kScratchBytes * nInst, 0, kScratchBytes * nInst));

    ACLRT_LAUNCH_KERNEL(enc_fused_1)
    (blockDim, stream, cDev, aHatDev, yDev, e1Dev, e2Dev, ekDev, kDev, rhoDev, rDev, tPubDev,
     gammaDev, mDev, wsNttDev, wsInttDev, scratchDev, kMatvecK, kMatvecN, kMatvecQ, kPrepNonce0,
     tiling, nInst, wsNttBytes);
    ++g_hostLaunchCount;
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(cHost, kCipherBytes * nInst, cDev, kCipherBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));
    CHECK_ACL(aclrtMemcpy(kHost, kSharedBytes * nInst, kDev, kSharedBytes * nInst,
                          ACL_MEMCPY_DEVICE_TO_HOST));

    if (!HostWritePacked(cHost, kHost, nInst)) {{
        return 53;
    }}

    CHECK_ACL(aclrtFree(cDev));
    CHECK_ACL(aclrtFree(kDev));
    CHECK_ACL(aclrtFree(ekDev));
    CHECK_ACL(aclrtFree(mDev));
    CHECK_ACL(aclrtFree(aHatDev));
    CHECK_ACL(aclrtFree(yDev));
    CHECK_ACL(aclrtFree(e1Dev));
    CHECK_ACL(aclrtFree(e2Dev));
    CHECK_ACL(aclrtFree(rhoDev));
    CHECK_ACL(aclrtFree(rDev));
    CHECK_ACL(aclrtFree(tPubDev));
    CHECK_ACL(aclrtFree(gammaDev));
    CHECK_ACL(aclrtFree(wsNttDev));
    CHECK_ACL(aclrtFree(wsInttDev));
    CHECK_ACL(aclrtFree(scratchDev));
    CHECK_ACL(aclrtFreeHost(cHost));
    CHECK_ACL(aclrtFreeHost(kHost));
    CHECK_ACL(aclrtFreeHost(ekHost));
    CHECK_ACL(aclrtFreeHost(mHost));
    CHECK_ACL(aclrtFreeHost(wsNttHost));
    CHECK_ACL(aclrtFreeHost(wsInttHost));
    CHECK_ACL(aclrtFreeHost(gammaHost));
    CHECK_ACL(aclrtFreeHost(tiling));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    if (g_hostLaunchCount != 1) {{
        std::printf("[cube-mi-enc] FATAL launch_count=%d\\n", g_hostLaunchCount);
        return 99;
    }}
    std::printf("[cube-mi-enc] OK launch=1 MULTI_INST=%u\\n", nInst);
    return 0;
}}
'''
    (dst / "main.cpp").write_text(content, encoding="utf-8")


def write_gen_data(dst: Path, param: str, k: int, ek: int, c: int) -> None:
    content = f'''#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""cube multi-inst Encaps gen_data：N 份 (ek|m)+golden；共享 M4_ntt/M4_intt/gammas/tiling。"""
from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

import numpy as np

_SCRIPT = Path(__file__).resolve().parent
_CASE = _SCRIPT.parent
_REPO = _CASE.parents[1]  # ascendc-tests/<case> → repo

sys.path.insert(0, str(_SCRIPT))

import ntt_kyber  # noqa: E402
import gen_inverse_matrix as inv  # noqa: E402

PARAM = "{param}"
K = {k}
EK_BYTES = {ek}
C_BYTES = {c}
M_BYTES = 32
K_BYTES = 32
MULTI_INST = int(os.environ.get("MULTI_INST", "2"))
BASE_SEED = int(os.environ.get("SEED_D", "20260619"))
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", str(K)))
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


def _one_fixture(seed_d: int, fix: Path) -> tuple[bytes, bytes, bytes, bytes]:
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
    ek = (fix / "ek_kem.bin").read_bytes()
    m = (fix / "m.bin").read_bytes()
    c = (fix / "c.bin").read_bytes()
    kk = (fix / "K.bin").read_bytes()
    if len(ek) != EK_BYTES or len(m) != M_BYTES or len(c) != C_BYTES or len(kk) != K_BYTES:
        raise SystemExit(
            f"bad sizes seed={{seed_d}} ek={{len(ek)}} m={{len(m)}} c={{len(c)}} K={{len(kk)}}"
        )
    return ek, m, c, kk


def main() -> int:
    if MULTI_INST < 1 or MULTI_INST > 20:
        raise SystemExit(f"MULTI_INST out of range: {{MULTI_INST}} (cube ≤20)")
    if bench != K:
        raise SystemExit(f"NTT_BENCH={{bench}} must equal K={{K}}")

    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    ek_all = bytearray()
    m_all = bytearray()
    c_all = bytearray()
    k_all = bytearray()
    seeds: list[int] = []
    for i in range(MULTI_INST):
        seed_d = BASE_SEED + i
        seeds.append(seed_d)
        fix = inp / "liboqs_fixture" / f"i{{i}}"
        ek, m, c, kk = _one_fixture(seed_d, fix)
        ek_all.extend(ek)
        m_all.extend(m)
        c_all.extend(c)
        k_all.extend(kk)

    ntt_kyber.M = ntt_kyber.kyber_ntt_matrix(n=n, q=q)
    m4_ntt = pack_m4_from_dense(ntt_kyber.M)
    m_inv = inv.build_mlkem_inverse_matrix_int32()
    m4_intt = pack_m4_from_dense(m_inv)
    gammas = gen_gammas()
    b_k, b_mu = barrett_params(q)
    r28 = (1 << 28) % int(q)
    tiling = np.array([n, bench, q, b_k, b_mu, r28], dtype=np.int32)

    (inp / "ek_kem.bin").write_bytes(bytes(ek_all))
    (inp / "m.bin").write_bytes(bytes(m_all))
    m4_ntt.tofile(inp / "M4_ntt.bin")
    m4_intt.tofile(inp / "M4_intt.bin")
    gammas.tofile(inp / "gammas.bin")
    tiling.tofile(inp / "tiling.bin")
    (out / "golden_c.bin").write_bytes(bytes(c_all))
    (out / "golden_K.bin").write_bytes(bytes(k_all))
    (out / "meta.txt").write_text(
        f"MULTI_INST={{MULTI_INST}}\\nBASE_SEED={{BASE_SEED}}\\nseeds={{seeds}}\\n"
        f"param={{PARAM}}\\nroute=cube-ntt\\n",
        encoding="utf-8",
    )
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_fixture MULTI_INST={{MULTI_INST}} BASE_SEED={{BASE_SEED}} "
        f"param={{PARAM}} cube\\n",
        encoding="utf-8",
    )
    print(f"[cube-mi-enc gen] MULTI_INST={{MULTI_INST}} param={{PARAM}} seeds={{seeds}}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
'''
    (dst / "scripts" / "gen_data.py").write_text(content, encoding="utf-8")


def write_verify(dst: Path, c: int) -> None:
    content = f'''#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""cube multi-inst Encaps verify：每 AIC 实例 c/K 切片 ≡ liboqs golden。"""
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
        print(f"[PASS] cube multi-inst Encaps N={{n}} all c/K ≡ liboqs max=0")
    else:
        print(f"[FAIL] cube multi-inst Encaps N={{n}}")
    return rc


if __name__ == "__main__":
    sys.exit(main())
'''
    (dst / "scripts" / "verify_result.py").write_text(content, encoding="utf-8")


def write_run_sh(dst: Path, name: str) -> None:
    """从 cube KeyGen multi-inst run.sh 改编（REPO_ROOT=../..；export MULTI_INST）。"""
    src = REPO / "ascendc-tests" / "probe-f203-cube-multi-inst-kem-keygen" / "run.sh"
    text = src.read_text(encoding="utf-8")
    text = text.replace("probe-f203-cube-multi-inst-kem-keygen", name)
    text = text.replace("KEM.KeyGen", "KEM.Encaps")
    text = text.replace("N 个 AIV 各跑 1 份完整 Encaps", "N 个 AIC 各跑 1 份完整 Encaps")
    text = text.replace("1 KeyGen per AIC", "1 Encaps per AIC")
    # 若仍残留 keygen 字样则再替换 SUCCESS 行
    text = re.sub(
        r"echo \"\[SUCCESS\].*\"",
        f'echo "[SUCCESS] {name} (${{RUN_MODE}}) MULTI_INST=${{MULTI_INST}} rounds=${{_pass}}/${{RUN_ROUNDS}}"',
        text,
        count=1,
    )
    path = dst / "run.sh"
    path.write_text(text, encoding="utf-8")
    path.chmod(path.stat().st_mode | 0o111)


def write_status_readme(dst: Path, name: str, param: str, tag: str) -> None:
    (dst / "STATUS.md").write_text(
        f'''# STATUS — {name}

| 项 | 值 |
|----|-----|
| 打开项 | **T23** cube Encaps 满卡 |
| 参数 | {tag}（param={param}） |
| Launch | **1** · `MIX_AIC_1_2` · `blockDim=MULTI_INST` |
| 实例索引 | AIC：`GetBlockIdx()`；AIV：`GetBlockIdx()/2`（**勿**直接拿 AIV 全局号当 AIC） |
| 默认 | `MULTI_INST=2` |
| 满卡目标 | `MULTI_INST=20` |
| Host CPU | 门禁：`MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4` |
| SIM | 待测 |
| NPU | 待测 |
| 升 Γ / 改 stable | **否** |

坑：误用 AIV `GetBlockIdx()` 当实例号 → AIV1 被当成 inactive → 跳过含 `SyncAll` 的路径 → **忙等死锁**。
禁在 SyncAll 前 `return`（inactive 核用 `u=0` 指针但 `if (active)` 跳过工作）。

更新：2026-09-29
''',
        encoding="utf-8",
    )
    (dst / "README.md").write_text(
        f'''# {name}

T23 · cube-ntt 多实例 **KEM.Encaps**（{tag}）。

- 源：stable cube-ntt encaps（只复制，不改 stable）
- `MULTI_INST=N` → `blockDim=N`，每 AIC 一份完整 Encaps
- 共享 LUT：`M4_ntt` / `M4_intt` / `gammas`；per-instance：`ek|m|c|K` 与中间 GM

```bash
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
```
''',
        encoding="utf-8",
    )


def main() -> None:
    for dst_name, src_rel, param, k, ek, c, c1, c2, tag in SPECS:
        src = REPO / src_rel
        dst = REPO / "ascendc-tests" / dst_name
        if not src.is_dir():
            raise SystemExit(f"missing source: {src}")
        print(f"[copy] {src.name} → {dst_name}")
        copy_tree(src, dst)
        write_kernel(dst, k, ek, c)
        write_main(dst, k, ek, c, c1, c2, dst_name)
        write_gen_data(dst, param, k, ek, c)
        write_verify(dst, c)
        write_run_sh(dst, dst_name)
        write_status_readme(dst, dst_name, param, tag)
        # ascendc-tests 深度：REPO_ROOT=../..（stable 为 ../../../../../..）
        cmake = dst / "CMakeLists.txt"
        ct = cmake.read_text(encoding="utf-8")
        ct = ct.replace(
            'set(REPO_ROOT "${TEST_ROOT}/../../../../../..")',
            'set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")',
        )
        ct = ct.replace('set(RUN_MODE "npu" CACHE STRING', 'set(RUN_MODE "cpu" CACHE STRING')
        ct = re.sub(
            r"project\([^)]+\)",
            f"project({dst_name.replace('-', '_')})",
            ct,
            count=1,
        )
        if "T23 cube multi-inst" not in ct:
            ct = "# T23 cube multi-inst KEM Encaps：MIX_AIC_1_2 · blockDim=N · 每 AIC 一实例\n" + ct
        cmake.write_text(ct, encoding="utf-8")
        print(f"[ok] {dst_name}")
    print("[done] 3 cube Encaps multi-inst probes")


if __name__ == "__main__":
    main()
