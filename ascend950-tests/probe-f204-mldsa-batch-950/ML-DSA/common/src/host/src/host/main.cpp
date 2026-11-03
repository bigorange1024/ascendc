/**
 * Host 侧示例 / 工具主程序对照源（common/src/host）。
 *
 * 正式吞吐测量以 tests/*benchmark.cpp + runtime.tar.gz 内 ELF 为准；
 * pqc.py build 不编译本文件。
 */
#include "pqc/tiling.hpp"

#include <acl/acl.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef ASCENDC_CPU_DEBUG
#include "aclrtlaunch_mldsa_poly.h"
#include "aclrtlaunch_mlkem_poly.h"
#else
#include "tikicpulib.h"
#ifndef GM_ADDR
#define GM_ADDR int8_t*
#endif
extern "C" void mlkem_poly(GM_ADDR, GM_ADDR, GM_ADDR, GM_ADDR, PqcPolyTiling);
extern "C" void mldsa_poly(GM_ADDR, GM_ADDR, GM_ADDR, GM_ADDR, PqcPolyTiling);
#endif

namespace {

template <class T>
std::vector<T> Read(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        throw std::runtime_error("cannot open " + path);
    const auto end = file.tellg();
    if (end <= 0)
        throw std::runtime_error("empty file " + path);
    const size_t bytes = static_cast<size_t>(end);
    if (bytes % sizeof(T))
        throw std::runtime_error("invalid byte size for " + path);
    std::vector<T> data(bytes / sizeof(T));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(bytes));
    return data;
}

template <class T>
void Write(const std::string& path, const std::vector<T>& data) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
        throw std::runtime_error("cannot create " + path);
    file.write(reinterpret_cast<const char*>(data.data()), data.size() * sizeof(T));
}

#ifndef ASCENDC_CPU_DEBUG
void Check(aclError code, const char* what) {
    if (code != ACL_ERROR_NONE)
        throw std::runtime_error(std::string(what) + ": aclError=" + std::to_string(code));
}
#endif

int PositiveEnv(const char* name, int fallback) {
    const char* raw = std::getenv(name);
    if (raw == nullptr || raw[0] == '\0')
        return fallback;
    const int value = std::atoi(raw);
    if (value <= 0)
        throw std::runtime_error(std::string(name) + " must be positive");
    return value;
}

#ifndef ASCENDC_CPU_DEBUG
void RunNpu(bool mlkem,
            const std::vector<int32_t>& x,
            const std::vector<int32_t>& y,
            const std::vector<int32_t>& roots,
            const ascend_pqc::PolyTiling& tiling,
            int warmups,
            int iterations,
            std::vector<int32_t>& output) {
    Check(aclInit(nullptr), "aclInit");
    Check(aclrtSetDevice(0), "aclrtSetDevice");
    aclrtStream stream = nullptr;
    Check(aclrtCreateStream(&stream), "aclrtCreateStream");
    void *xd = nullptr, *yd = nullptr, *zd = nullptr, *rd = nullptr;
    const size_t bytes = x.size() * sizeof(int32_t);
    const size_t rootBytes = roots.size() * sizeof(int32_t);
    Check(aclrtMalloc(&xd, bytes, ACL_MEM_MALLOC_HUGE_FIRST), "malloc x");
    Check(aclrtMalloc(&yd, bytes, ACL_MEM_MALLOC_HUGE_FIRST), "malloc y");
    Check(aclrtMalloc(&zd, bytes, ACL_MEM_MALLOC_HUGE_FIRST), "malloc z");
    Check(aclrtMalloc(&rd, rootBytes, ACL_MEM_MALLOC_HUGE_FIRST), "malloc roots");
    Check(aclrtMemcpy(xd, bytes, x.data(), bytes, ACL_MEMCPY_HOST_TO_DEVICE), "copy x");
    Check(aclrtMemcpy(yd, bytes, y.data(), bytes, ACL_MEMCPY_HOST_TO_DEVICE), "copy y");
    Check(aclrtMemcpy(rd, rootBytes, roots.data(), rootBytes, ACL_MEMCPY_HOST_TO_DEVICE),
          "copy roots");
    ascend_pqc::PolyTiling* th = nullptr;
    Check(aclrtMallocHost(reinterpret_cast<void**>(&th), sizeof(*th)), "malloc tiling host");
    *th = tiling;
    // Exactly one MIX block: one AIC and its two AIVs.  Never replace this 1
    // with batch size; scaling to more AI Cores is intentionally out of scope.
    for (int i = 0; i < warmups; ++i) {
        if (mlkem)
            ACLRT_LAUNCH_KERNEL(mlkem_poly)(1, stream, xd, yd, zd, rd, th);
        else
            ACLRT_LAUNCH_KERNEL(mldsa_poly)(1, stream, xd, yd, zd, rd, th);
    }
    Check(aclrtSynchronizeStream(stream), "warmup synchronize");
    const auto begin = std::chrono::steady_clock::now();
    for (int i = 0; i < iterations; ++i) {
        if (mlkem)
            ACLRT_LAUNCH_KERNEL(mlkem_poly)(1, stream, xd, yd, zd, rd, th);
        else
            ACLRT_LAUNCH_KERNEL(mldsa_poly)(1, stream, xd, yd, zd, rd, th);
    }
    Check(aclrtSynchronizeStream(stream), "timed synchronize");
    const auto end = std::chrono::steady_clock::now();
    const double totalUs = std::chrono::duration<double, std::micro>(end - begin).count();
    std::cout << "TIMING host_enqueue_and_device_sync_us_per_launch=" << totalUs / iterations
              << " batch=" << tiling.batch << " iterations=" << iterations << '\n';
    output.resize(x.size());
    Check(aclrtMemcpy(output.data(), bytes, zd, bytes, ACL_MEMCPY_DEVICE_TO_HOST), "copy output");
    Check(aclrtFreeHost(th), "free tiling host");
    Check(aclrtFree(xd), "free x");
    Check(aclrtFree(yd), "free y");
    Check(aclrtFree(zd), "free z");
    Check(aclrtFree(rd), "free roots");
    Check(aclrtDestroyStream(stream), "destroy stream");
    Check(aclrtResetDevice(0), "reset device");
    Check(aclFinalize(), "aclFinalize");
}
#else
void RunCpu(bool mlkem,
            const std::vector<int32_t>& x,
            const std::vector<int32_t>& y,
            const std::vector<int32_t>& roots,
            const ascend_pqc::PolyTiling& tiling,
            int,
            int,
            std::vector<int32_t>& output) {
    const size_t bytes = x.size() * sizeof(int32_t);
    auto* xd = static_cast<uint8_t*>(AscendC::GmAlloc(bytes));
    auto* yd = static_cast<uint8_t*>(AscendC::GmAlloc(bytes));
    auto* zd = static_cast<uint8_t*>(AscendC::GmAlloc(bytes));
    auto* rd = static_cast<uint8_t*>(
        AscendC::GmAlloc(std::max<size_t>(roots.size() * sizeof(int32_t), 1024)));
    std::memcpy(xd, x.data(), bytes);
    std::memcpy(yd, y.data(), bytes);
    std::memset(zd, 0, bytes);
    std::memcpy(rd, roots.data(), roots.size() * sizeof(int32_t));
    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    if (mlkem)
        ICPU_RUN_KF(mlkem_poly, 1, xd, yd, zd, rd, tiling);
    else
        ICPU_RUN_KF(mldsa_poly, 1, xd, yd, zd, rd, tiling);
    output.resize(x.size());
    std::memcpy(output.data(), zd, bytes);
    AscendC::GmFree(xd);
    AscendC::GmFree(yd);
    AscendC::GmFree(zd);
    AscendC::GmFree(rd);
}
#endif

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 3 || (std::string(argv[1]) != "mlkem" && std::string(argv[1]) != "mldsa")) {
            std::cerr << "usage: ascend_pqc_runner mlkem|mldsa CASE_DIRECTORY\n";
            return 2;
        }
        const std::string dir = argv[2];
        const bool mlkem = std::string(argv[1]) == "mlkem";
        auto x = Read<int32_t>(dir + "/x.bin");
        auto y = Read<int32_t>(dir + "/y.bin");
        auto roots = Read<int32_t>(dir + "/zetas.bin");
        auto rawTiling = Read<int32_t>(dir + "/tiling.bin");
        if (rawTiling.size() != 5)
            throw std::runtime_error("tiling.bin must have five int32 fields");
        ascend_pqc::PolyTiling tiling{};
        std::memcpy(&tiling, rawTiling.data(), sizeof(tiling));
        if (!ascend_pqc::IsValid(tiling) ||
            x.size() != static_cast<size_t>(ascend_pqc::ElementCount(tiling)) ||
            y.size() != x.size())
            throw std::runtime_error("case shape/tiling validation failed");
        const bool vectorAlignedLanes =
            mlkem ? (tiling.lanesPerAiv % 8 == 0)
                  : (tiling.lanesPerAiv == 1 || tiling.lanesPerAiv % 8 == 0);
        if (!vectorAlignedLanes)
            throw std::runtime_error("unsupported lanesPerAiv: ML-KEM requires a multiple of 8; "
                                     "ML-DSA requires 1 or a multiple of 8");
        std::vector<int32_t> output;
        const int warmups = PositiveEnv("PQC_WARMUPS", 5);
        const int iterations = PositiveEnv("PQC_ITERATIONS", 30);
#ifdef ASCENDC_CPU_DEBUG
        RunCpu(mlkem, x, y, roots, tiling, warmups, iterations, output);
#else
        RunNpu(mlkem, x, y, roots, tiling, warmups, iterations, output);
#endif
        Write(dir + "/output.bin", output);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << '\n';
        return 1;
    }
}
