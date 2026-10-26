/**
 * @file main.cpp
 * @brief Host：Verify · MULTI_INST · RUN_ITERS（同输入循环 R 次）。
 */
#include "data_utils.h"
#include "params.hpp"
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
#include "vendor/aiv_ntt/generated/constants.hpp"
#include "vendor/aiv_ntt/generated/tables.hpp"
#include "vendor/aiv_ntt/generated/intt_tables.hpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_aiv_mldsa_verify_gm.h"
#else
#include "tikicpulib.h"
#include <chrono>
#ifndef GM_ADDR
#define GM_ADDR int8_t *
#endif
extern "C" void aiv_mldsa_verify_gm(GM_ADDR pk, GM_ADDR sig, GM_ADDR msg, GM_ADDR ok,
                                    GM_ADDR workspace, GM_ADDR mlen_buf, uint32_t nInst,
                                    uint32_t nIters);
#endif
namespace {
constexpr size_t kPkBytes = mldsa44_verify_device::kPublicKeyBytes;
constexpr size_t kSigBytes = mldsa44_verify_device::kSigBytes;
constexpr size_t kWsBytes = mldsa44_verify_device::kWorkspaceBytes;
constexpr size_t kMaxMsg = mldsa44_verify_device::kMaxMsgBytes;
uint32_t ParseU32Env(const char *name, uint32_t def, uint32_t lo, uint32_t hi) {
    const char *e = std::getenv(name);
    if (e == nullptr || e[0] == '\0') return def;
    char *end = nullptr; unsigned long v = std::strtoul(e, &end, 10);
    if (end == e || *end != '\0' || v < lo || v > hi) { std::printf("[FATAL] %s\n", name); std::exit(2); }
    return static_cast<uint32_t>(v);
}
void FillAivNttTables(uint8_t *wsBytes) {
#if defined(VERIFY_NTT_AIV) && VERIFY_NTT_AIV
    auto *ws = reinterpret_cast<int32_t *>(wsBytes);
    std::memcpy(ws + mldsa44_verify_device::kWsAivRoots, single_ntt::kDsaRoots, sizeof(int32_t) * mldsa44_verify_device::kAivRootWords);
    std::memcpy(ws + mldsa44_verify_device::kWsAivMap, single_ntt::kDsaPermutations, sizeof(uint32_t) * mldsa44_verify_device::kAivMapWords);
    std::memcpy(ws + mldsa44_verify_device::kWsAivInttRoots, single_ntt::kInttRoots, sizeof(int32_t) * mldsa44_verify_device::kAivRootWords);
    std::memcpy(ws + mldsa44_verify_device::kWsAivInttScale, single_ntt::kInttScaleF, sizeof(int32_t) * mldsa44_verify_device::kAivInttScaleWords);
    std::memcpy(ws + mldsa44_verify_device::kWsAivInttMap, single_ntt::kInttPermutations, sizeof(uint32_t) * mldsa44_verify_device::kAivMapWords);
#else
    (void)wsBytes;
#endif
}
}
int32_t main() {
    const uint32_t nInst = ParseU32Env("MULTI_INST", 1u, 1u, 64u);
    const uint32_t nIters = ParseU32Env("RUN_ITERS", 1u, 1u, 100000u);
    const uint32_t blockDim = nInst;
    std::printf("[MULTI_INST] N=%u\n[RUN_ITERS] R=%u\n[THROUGHPUT_SHAPE] total_verifies=%llu\n",
                nInst, nIters, (unsigned long long)nInst * nIters);
#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    uint8_t *pkBuf=(uint8_t*)AscendC::GmAlloc(kPkBytes*nInst);
    uint8_t *sigBuf=(uint8_t*)AscendC::GmAlloc(kSigBytes*nInst);
    uint8_t *msgBuf=(uint8_t*)AscendC::GmAlloc(kMaxMsg*nInst);
    uint8_t *okBuf=(uint8_t*)AscendC::GmAlloc(mldsa44_verify_device::kOkStrideBytes*nInst);
    uint8_t *wsBuf=(uint8_t*)AscendC::GmAlloc(kWsBytes*nInst);
    uint8_t *mlenBuf=(uint8_t*)AscendC::GmAlloc(4*nInst);
    size_t rs=0;
    if (!ReadFile("./input/pk.bin", rs, pkBuf, kPkBytes*nInst) || rs!=kPkBytes*nInst) return 1;
    if (!ReadFile("./input/sig.bin", rs, sigBuf, kSigBytes*nInst) || rs!=kSigBytes*nInst) return 1;
    if (!ReadFile("./input/mlen.bin", rs, mlenBuf, 4*nInst) || rs!=4*nInst) return 1;
    const uint32_t mlen0 = (uint32_t)mlenBuf[0]|(uint32_t)mlenBuf[1]<<8|(uint32_t)mlenBuf[2]<<16|(uint32_t)mlenBuf[3]<<24;
    std::memset(msgBuf,0,kMaxMsg*nInst);
    if (!ReadFile("./input/msg.bin", rs, msgBuf, kMaxMsg*nInst) || rs!=kMaxMsg*nInst) {
        if (!ReadFile("./input/msg.bin", rs, msgBuf, mlen0*nInst) || rs!=mlen0*nInst) return 1;
        for (uint32_t i=nInst;i-->0;) std::memmove(msgBuf+i*kMaxMsg, msgBuf+i*mlen0, mlen0);
    }
    std::memset(okBuf,0,mldsa44_verify_device::kOkStrideBytes*nInst); std::memset(wsBuf,0,kWsBytes*nInst);
    for (uint32_t i=0;i<nInst;++i) FillAivNttTables(wsBuf+i*kWsBytes);
    ICPU_RUN_KF(aiv_mldsa_verify_gm, blockDim, pkBuf, sigBuf, msgBuf, okBuf, wsBuf, mlenBuf, nInst, nIters);
    {
        // 设备 ok 槽 32B/实例 → 落盘 4B LE/实例
        uint8_t packed[4 * 64];
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(packed + i * 4, okBuf + i * mldsa44_verify_device::kOkStrideBytes, 4);
        }
        if (!WriteFile("./output/ok.bin", packed, 4 * nInst)) return 2;
    }
    AscendC::GmFree((void*)pkBuf);AscendC::GmFree((void*)sigBuf);AscendC::GmFree((void*)msgBuf);
    AscendC::GmFree((void*)okBuf);AscendC::GmFree((void*)wsBuf);AscendC::GmFree((void*)mlenBuf);
#else
    CHECK_ACL(aclInit(nullptr)); int32_t deviceId=0; CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream=nullptr; CHECK_ACL(aclrtCreateStream(&stream));
    uint8_t *pkH=nullptr,*sigH=nullptr,*msgH=nullptr,*okH=nullptr,*wsH=nullptr,*mlenH=nullptr;
    uint8_t *pkD=nullptr,*sigD=nullptr,*msgD=nullptr,*okD=nullptr,*wsD=nullptr,*mlenD=nullptr;
    CHECK_ACL(aclrtMallocHost((void**)&pkH,kPkBytes*nInst));
    CHECK_ACL(aclrtMallocHost((void**)&sigH,kSigBytes*nInst));
    CHECK_ACL(aclrtMallocHost((void**)&msgH,kMaxMsg*nInst));
    CHECK_ACL(aclrtMallocHost((void**)&okH,mldsa44_verify_device::kOkStrideBytes*nInst));
    CHECK_ACL(aclrtMallocHost((void**)&wsH,kWsBytes*nInst));
    CHECK_ACL(aclrtMallocHost((void**)&mlenH,4*nInst));
    size_t rs=0;
    if (!ReadFile("./input/pk.bin", rs, pkH, kPkBytes*nInst)||rs!=kPkBytes*nInst) return 1;
    if (!ReadFile("./input/sig.bin", rs, sigH, kSigBytes*nInst)||rs!=kSigBytes*nInst) return 1;
    if (!ReadFile("./input/mlen.bin", rs, mlenH, 4*nInst)||rs!=4*nInst) return 1;
    const uint32_t mlen0=(uint32_t)mlenH[0]|(uint32_t)mlenH[1]<<8|(uint32_t)mlenH[2]<<16|(uint32_t)mlenH[3]<<24;
    std::memset(msgH,0,kMaxMsg*nInst);
    if (!ReadFile("./input/msg.bin", rs, msgH, kMaxMsg*nInst)||rs!=kMaxMsg*nInst) {
        if (!ReadFile("./input/msg.bin", rs, msgH, mlen0*nInst)||rs!=mlen0*nInst) return 1;
        for (uint32_t i=nInst;i-->0;) std::memmove(msgH+i*kMaxMsg, msgH+i*mlen0, mlen0);
    }
    std::memset(okH,0,mldsa44_verify_device::kOkStrideBytes*nInst); std::memset(wsH,0,kWsBytes*nInst);
    for (uint32_t i=0;i<nInst;++i) FillAivNttTables(wsH+i*kWsBytes);
    CHECK_ACL(aclrtMalloc((void**)&pkD,kPkBytes*nInst,ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void**)&sigD,kSigBytes*nInst,ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void**)&msgD,kMaxMsg*nInst,ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void**)&okD,mldsa44_verify_device::kOkStrideBytes*nInst,ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void**)&wsD,kWsBytes*nInst,ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void**)&mlenD,4*nInst,ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(pkD,kPkBytes*nInst,pkH,kPkBytes*nInst,ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(sigD,kSigBytes*nInst,sigH,kSigBytes*nInst,ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(msgD,kMaxMsg*nInst,msgH,kMaxMsg*nInst,ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(wsD,kWsBytes*nInst,wsH,kWsBytes*nInst,ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(mlenD,4*nInst,mlenH,4*nInst,ACL_MEMCPY_HOST_TO_DEVICE));
    auto tIo0 = std::chrono::steady_clock::now();
    ACLRT_LAUNCH_KERNEL(aiv_mldsa_verify_gm)(blockDim,stream,pkD,sigD,msgD,okD,wsD,mlenD,nInst,nIters);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(okH,mldsa44_verify_device::kOkStrideBytes*nInst,okD,mldsa44_verify_device::kOkStrideBytes*nInst,ACL_MEMCPY_DEVICE_TO_HOST));
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
    {
        uint8_t packed[4 * 64];
        for (uint32_t i = 0; i < nInst; ++i) {
            std::memcpy(packed + i * 4, okH + i * mldsa44_verify_device::kOkStrideBytes, 4);
        }
        if (!WriteFile("./output/ok.bin", packed, 4 * nInst)) return 2;
    }
    CHECK_ACL(aclrtFree(pkD));CHECK_ACL(aclrtFree(sigD));CHECK_ACL(aclrtFree(msgD));
    CHECK_ACL(aclrtFree(okD));CHECK_ACL(aclrtFree(wsD));CHECK_ACL(aclrtFree(mlenD));
    CHECK_ACL(aclrtFreeHost(pkH));CHECK_ACL(aclrtFreeHost(sigH));CHECK_ACL(aclrtFreeHost(msgH));
    CHECK_ACL(aclrtFreeHost(okH));CHECK_ACL(aclrtFreeHost(wsH));CHECK_ACL(aclrtFreeHost(mlenH));
    CHECK_ACL(aclrtDestroyStream(stream));CHECK_ACL(aclrtResetDevice(deviceId));CHECK_ACL(aclFinalize());
#endif
    return 0;
}
