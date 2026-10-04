/**
 * @file main.cpp
 * @brief Host：ML-DSA cube-intt 探针（cpu / sim）。
 *
 * 与 cube-ntt 同 Host 契约；BAT 由 gen 选择 inverse。禁运行时引用 thirdparty/、aiv-ntt。
 */
#include "data_utils.h"
#include "op_kernel/ntt_tiling_data.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#include "aclrtlaunch_ntt.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR uint8_t *
#endif
extern "C" void ntt(GM_ADDR x, GM_ADDR matrixPhase1, GM_ADDR matrixPhase2, GM_ADDR twiddlePhase12, GM_ADDR z,
    GM_ADDR workspace, GM_ADDR tiling);
#endif

namespace {

constexpr size_t kMinGmAllocBytes = 1024;
constexpr size_t kSystemWorkspaceBytes = 16UL * 1024UL * 1024UL;
constexpr int32_t kMaxLaunchBlockDim = 16;
constexpr size_t kBatTileCount = 16; // fixed 4x4 buffer; ML-DSA uses first 9

size_t CeilDiv(size_t a, size_t b)
{
    return (a + b - 1) / b;
}

void PackSingleBatMatrixToB1Nz(
    const std::vector<int8_t>& src, size_t srcOffset, size_t n, std::vector<int8_t>& dst, size_t dstOffset)
{
    constexpr size_t kBlock = 32;
    constexpr size_t nBlock = 32;
    const size_t kBlockCount = CeilDiv(n, kBlock);
    const size_t nBlockCount = CeilDiv(n, nBlock);
    const size_t tileBytes = kBlock * nBlock;

    std::fill(dst.begin() + static_cast<std::ptrdiff_t>(dstOffset),
        dst.begin() + static_cast<std::ptrdiff_t>(dstOffset + n * n), static_cast<int8_t>(0));

    for (size_t nb = 0; nb < nBlockCount; ++nb) {
        for (size_t kb = 0; kb < kBlockCount; ++kb) {
            const size_t tileBase = dstOffset + (nb * kBlockCount + kb) * tileBytes;
            for (size_t kr = 0; kr < kBlock; ++kr) {
                const size_t srcRow = kb * kBlock + kr;
                if (srcRow >= n) {
                    break;
                }
                for (size_t nc = 0; nc < nBlock; ++nc) {
                    const size_t srcCol = nb * nBlock + nc;
                    if (srcCol >= n) {
                        break;
                    }
                    dst[tileBase + kr * nBlock + nc] = src[srcOffset + srcRow * n + srcCol];
                }
            }
        }
    }
}

std::vector<int8_t> PrepackBatMatricesToB1Nz(const std::vector<int8_t>& raw, size_t n)
{
    const size_t perMatrixBytes = n * n;
    std::vector<int8_t> packed(raw.size(), 0);
    const size_t matrixCount = raw.size() / perMatrixBytes;
    for (size_t matIdx = 0; matIdx < matrixCount; ++matIdx) {
        const size_t offset = matIdx * perMatrixBytes;
        PackSingleBatMatrixToB1Nz(raw, offset, n, packed, offset);
    }
    return packed;
}

template <typename T>
bool ReadBinary(const std::string& path, std::vector<T>& out)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return false;
    }
    const std::streamsize bytes = file.tellg();
    if (bytes < 0 || bytes % static_cast<std::streamsize>(sizeof(T)) != 0) {
        return false;
    }
    out.resize(static_cast<size_t>(bytes) / sizeof(T));
    file.seekg(0, std::ios::beg);
    return file.read(reinterpret_cast<char*>(out.data()), bytes).good();
}

template <typename T>
bool WriteBinary(const std::string& path, const T* data, size_t elemCount)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }
    file.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(elemCount * sizeof(T)));
    return file.good();
}

} // namespace

int32_t main()
{
    std::vector<int32_t> input;
    std::vector<int32_t> golden;
    std::vector<int32_t> twiddle;
    std::vector<int8_t> matrixPhase1Raw;
    std::vector<int8_t> matrixPhase2Raw;
    std::vector<NttTilingData> tilingVector;
    if (!ReadBinary("input/input_x.bin", input) || !ReadBinary("output/golden.bin", golden) ||
        !ReadBinary("input/twiddle_phase12.bin", twiddle) || !ReadBinary("input/M_phase1.bin", matrixPhase1Raw) ||
        !ReadBinary("input/M_phase2.bin", matrixPhase2Raw) ||
        !ReadBinary("input/input_tiling.bin", tilingVector) || tilingVector.size() != 1U) {
        return 1;
    }

    NttTilingData tiling = tilingVector[0];
    if (tiling.q != 8380417 || tiling.n != 256) {
        return 2;
    }
    const int32_t launchBlockDim = tiling_one::LaunchBlockDim(tiling);
    if (launchBlockDim <= 0 || launchBlockDim > kMaxLaunchBlockDim) {
        return 3;
    }

    std::vector<int8_t> matrixPhase1 =
        PrepackBatMatricesToB1Nz(matrixPhase1Raw, static_cast<size_t>(tiling.phase1KernelN));
    std::vector<int8_t> matrixPhase2 =
        PrepackBatMatricesToB1Nz(matrixPhase2Raw, static_cast<size_t>(tiling.phase2KernelN));
    const size_t phase1Bytes = static_cast<size_t>(tiling.rnsChannels) * kBatTileCount *
        static_cast<size_t>(tiling.phase1KernelN) * static_cast<size_t>(tiling.phase1KernelN);
    const size_t phase2Bytes = static_cast<size_t>(tiling.rnsChannels) * kBatTileCount *
        static_cast<size_t>(tiling.phase2KernelN) * static_cast<size_t>(tiling.phase2KernelN);
    if (matrixPhase1.size() != phase1Bytes || matrixPhase2.size() != phase2Bytes) {
        return 4;
    }

    const FourStepWorkspaceLayout layout = tiling_fourstep::MakeWorkspaceLayout(tiling);
    const size_t xBytes = input.size() * sizeof(int32_t);
    const size_t zBytes = golden.size() * sizeof(int32_t);
    const size_t m1Bytes = matrixPhase1.size() * sizeof(int8_t);
    const size_t m2Bytes = matrixPhase2.size() * sizeof(int8_t);
    const size_t twBytes = twiddle.size() * sizeof(int32_t);
    const size_t tilingBytes = sizeof(NttTilingData);

#ifdef ASCENDC_CPU_DEBUG
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    uint8_t *xBuf = (uint8_t *)AscendC::GmAlloc(std::max(xBytes, kMinGmAllocBytes));
    uint8_t *zBuf = (uint8_t *)AscendC::GmAlloc(std::max(zBytes, kMinGmAllocBytes));
    uint8_t *m1Buf = (uint8_t *)AscendC::GmAlloc(std::max(m1Bytes, kMinGmAllocBytes));
    uint8_t *m2Buf = (uint8_t *)AscendC::GmAlloc(std::max(m2Bytes, kMinGmAllocBytes));
    uint8_t *twBuf = (uint8_t *)AscendC::GmAlloc(std::max(twBytes, kMinGmAllocBytes));
    uint8_t *wsBuf = (uint8_t *)AscendC::GmAlloc(std::max(layout.totalBytes, kMinGmAllocBytes));
    uint8_t *tilingBuf = (uint8_t *)AscendC::GmAlloc(std::max(tilingBytes, kMinGmAllocBytes));
    if (xBuf == nullptr || zBuf == nullptr || m1Buf == nullptr || m2Buf == nullptr || twBuf == nullptr ||
        wsBuf == nullptr || tilingBuf == nullptr) {
        return 5;
    }
    std::memcpy(xBuf, input.data(), xBytes);
    std::memcpy(m1Buf, matrixPhase1.data(), m1Bytes);
    std::memcpy(m2Buf, matrixPhase2.data(), m2Bytes);
    std::memcpy(twBuf, twiddle.data(), twBytes);
    std::memset(wsBuf, 0, layout.totalBytes);
    std::memcpy(tilingBuf, &tiling, tilingBytes);

    ICPU_RUN_KF(ntt, launchBlockDim, xBuf, m1Buf, m2Buf, twBuf, zBuf, wsBuf, tilingBuf);

    if (!WriteBinary("output/dst.bin", reinterpret_cast<const int32_t *>(zBuf), golden.size())) {
        return 6;
    }
    AscendC::GmFree((void *)xBuf);
    AscendC::GmFree((void *)zBuf);
    AscendC::GmFree((void *)m1Buf);
    AscendC::GmFree((void *)m2Buf);
    AscendC::GmFree((void *)twBuf);
    AscendC::GmFree((void *)wsBuf);
    AscendC::GmFree((void *)tilingBuf);
#else
    CHECK_ACL(aclInit(nullptr));
    int32_t deviceId = 0;
    CHECK_ACL(aclrtSetDevice(deviceId));
    aclrtStream stream = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));

    uint8_t *xHost = nullptr, *zHost = nullptr, *m1Host = nullptr, *m2Host = nullptr, *twHost = nullptr,
            *tilingHost = nullptr;
    uint8_t *xDev = nullptr, *zDev = nullptr, *m1Dev = nullptr, *m2Dev = nullptr, *twDev = nullptr, *wsDev = nullptr,
            *tilingDev = nullptr;
    const size_t wsBytes = kSystemWorkspaceBytes + layout.totalBytes;

    CHECK_ACL(aclrtMallocHost((void **)(&xHost), xBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&zHost), zBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&m1Host), m1Bytes));
    CHECK_ACL(aclrtMallocHost((void **)(&m2Host), m2Bytes));
    CHECK_ACL(aclrtMallocHost((void **)(&twHost), twBytes));
    CHECK_ACL(aclrtMallocHost((void **)(&tilingHost), tilingBytes));
    std::memcpy(xHost, input.data(), xBytes);
    std::memcpy(m1Host, matrixPhase1.data(), m1Bytes);
    std::memcpy(m2Host, matrixPhase2.data(), m2Bytes);
    std::memcpy(twHost, twiddle.data(), twBytes);
    std::memcpy(tilingHost, &tiling, tilingBytes);

    CHECK_ACL(aclrtMalloc((void **)&xDev, xBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&zDev, zBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&m1Dev, m1Bytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&m2Dev, m2Bytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&twDev, twBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&wsDev, wsBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc((void **)&tilingDev, tilingBytes, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(xDev, xBytes, xHost, xBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(m1Dev, m1Bytes, m1Host, m1Bytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(m2Dev, m2Bytes, m2Host, m2Bytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(twDev, twBytes, twHost, twBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(tilingDev, tilingBytes, tilingHost, tilingBytes, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemset(wsDev, wsBytes, 0, wsBytes));

    ACLRT_LAUNCH_KERNEL(ntt)
    (launchBlockDim, stream, xDev, m1Dev, m2Dev, twDev, zDev, wsDev, tilingDev);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(zHost, zBytes, zDev, zBytes, ACL_MEMCPY_DEVICE_TO_HOST));
    if (!WriteBinary("output/dst.bin", reinterpret_cast<const int32_t *>(zHost), golden.size())) {
        return 6;
    }

    CHECK_ACL(aclrtFree(xDev));
    CHECK_ACL(aclrtFree(zDev));
    CHECK_ACL(aclrtFree(m1Dev));
    CHECK_ACL(aclrtFree(m2Dev));
    CHECK_ACL(aclrtFree(twDev));
    CHECK_ACL(aclrtFree(wsDev));
    CHECK_ACL(aclrtFree(tilingDev));
    CHECK_ACL(aclrtFreeHost(xHost));
    CHECK_ACL(aclrtFreeHost(zHost));
    CHECK_ACL(aclrtFreeHost(m1Host));
    CHECK_ACL(aclrtFreeHost(m2Host));
    CHECK_ACL(aclrtFreeHost(twHost));
    CHECK_ACL(aclrtFreeHost(tilingHost));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(deviceId));
    CHECK_ACL(aclFinalize());
#endif
    return 0;
}
