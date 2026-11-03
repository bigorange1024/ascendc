/**
 * ML-DSA 批处理 Host 运行时实现（PqcMldsaBatchRuntime）。
 *
 * Run：分配 HBM/workspace、可选 matrix_batch / verify_cube，再 launch independent_batch。
 * Metrics：返回 device_us（Event）与 AIV 数；对外吞吐 KPI 用 benchmark 的 Host 墙钟。
 */
#include "mldsa_batch_runtime.hpp"
#include "aclrtlaunch_mldsa_flow_independent_batch.h"
#include "aclrtlaunch_mldsa_matrix_batch.h"
#include "device_erase.hpp"
#include "host_erase.hpp"
#ifdef PQC_MLDSA_VERIFY_CUBE_AVAILABLE
#include "aclrtlaunch_mldsa_verify_cube_bridge.h"
#endif
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace {
size_t align32(size_t n) {
    return (n + 31) & ~size_t(31);
}
void wipe(void* p, size_t n) {
    PqcEraseHost(p, n);
}
} // namespace
bool PqcMldsaBatchRuntime::Check(aclError code, const char* action) {
    if (code == ACL_SUCCESS)
        return true;
    error_ = std::string(action) + ": aclError=" + std::to_string(code);
    return false;
}
/** Release：同步流并释放 device/host/tiling/event（含敏感擦除）。 */
void PqcMldsaBatchRuntime::Release() {
    if (stream_)
        (void) aclrtSynchronizeStream(stream_);
#ifdef PQC_MLDSA_VERIFY_CUBE_AVAILABLE
    verifyCube_.Free();
    if (verifyDense_) {
        (void) aclrtMemset(verifyDense_, verifyCapacity_, 0, verifyCapacity_);
        (void) aclrtFree(verifyDense_);
    }
    verifyDense_ = nullptr;
    verifyCapacity_ = 0;
#endif
    if (device_) {
        (void) aclrtMemset(device_, capacity_, 0, capacity_);
        (void) aclrtFree(device_);
    }
    if (workspace_) {
        (void) aclrtMemset(workspace_, workspaceCapacity_, 0, workspaceCapacity_);
        (void) aclrtFree(workspace_);
    }
    if (host_) {
        wipe(host_, capacity_);
        (void) aclrtFreeHost(host_);
    }
    if (tiling_)
        (void) aclrtFreeHost(tiling_);
    if (matrixTiling_)
        (void) aclrtFreeHost(matrixTiling_);
    if (begin_)
        (void) aclrtDestroyEvent(begin_);
    if (end_)
        (void) aclrtDestroyEvent(end_);
    if (stream_)
        (void) aclrtDestroyStream(stream_);
    stream_ = nullptr;
    begin_ = end_ = nullptr;
    tiling_ = matrixTiling_ = nullptr;
    host_ = nullptr;
    device_ = workspace_ = nullptr;
    capacity_ = workspaceCapacity_ = 0;
    physicalAivs_ = 0;
}
/** Clear：加锁后 Release，供 API 层复位。 */
void PqcMldsaBatchRuntime::Clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    Release();
}
/** Metrics：返回最近一次 Run 的 device_us 与物理 AIV 数（旁路指标）。 */
int PqcMldsaBatchRuntime::Metrics(double* us, int* cores) {
    if (!us || !cores)
        return PQC_ERROR_INVALID_ARGUMENT;
    std::lock_guard<std::mutex> lock(mutex_);
    *us = deviceUs_;
    *cores = aivs_;
    return PQC_SUCCESS;
}
/**
 * Run：950 批主路径 Host 侧。
 * 可选 matrix_batch / verify_cube 预阶段 → aclrtlaunch_mldsa_flow_independent_batch → 同步。
 * device Event 写入 Metrics；对外吞吐 KPI 仍用 benchmark Host 墙钟。
 */
int PqcMldsaBatchRuntime::Run(aclrtContext context,
                              void* roots,
                              int cores,
                              PqcMldsaFlowTiling shape,
                              pqc_mldsa_batch_operation_t operation,
                              pqc_mldsa_npu_batch_item_t* items,
                              size_t count) {
    if (!items || !count || count > 32768 || operation < 0 || operation > 1)
        return PQC_ERROR_INVALID_ARGUMENT;
    std::lock_guard<std::mutex> lock(mutex_);
    error_.clear();
    deviceUs_ = 0;
    aivs_ = 0;
    const bool sign = operation == PQC_MLDSA_BATCH_SIGN;
    const char* cubeOption = std::getenv("PQC_MLDSA_VERIFY_CUBE");
    if (cubeOption && std::strcmp(cubeOption, "0") && std::strcmp(cubeOption, "1"))
        return PQC_ERROR_INVALID_ARGUMENT;
    const bool useVerifyCube = !sign && cubeOption && std::strcmp(cubeOption, "1") == 0;
#ifndef PQC_MLDSA_VERIFY_CUBE_AVAILABLE
    if (useVerifyCube) {
        error_ = "ML-DSA Verify Cube is not compiled";
        return PQC_ERROR_INVALID_ARGUMENT;
    }
#endif
    const char* matrixOption = std::getenv("PQC_MLDSA_BATCH_MATRIX");
    char* matrixEnd = nullptr;
    const long matrixWidth =
        matrixOption ? std::strtol(matrixOption, &matrixEnd, 10) : (count >= 56 ? 64 : 0);
    if ((matrixOption && (!*matrixOption || *matrixEnd)) ||
        (matrixWidth != 0 && matrixWidth != 8 && matrixWidth != 16 && matrixWidth != 32 &&
         matrixWidth != 64)) {
        error_ = "PQC_MLDSA_BATCH_MATRIX must be 0, 8, 16, 32, or 64";
        return PQC_ERROR_INVALID_ARGUMENT;
    }
    const size_t keyBytes = sign ? shape.secretKeyBytes : shape.publicKeyBytes;
    const size_t messageBytes = items[0].message_size, contextBytes = items[0].context_size;
    if (messageBytes > (1U << 20) || contextBytes > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    for (size_t i = 0; i < count; ++i) {
        items[i].status = PQC_ERROR_CRYPTO;
        items[i].attempts = 0;
    }
    for (size_t i = 0; i < count; ++i) {
        auto& q = items[i];
        if (q.message_size != messageBytes || q.context_size != contextBytes)
            return PQC_ERROR_INVALID_ARGUMENT;
        if (!q.signature || q.signature_size < size_t(shape.signatureBytes) ||
            (!sign && q.signature_size != size_t(shape.signatureBytes)) || !q.key ||
            q.key_size < keyBytes || (messageBytes && !q.message) || (contextBytes && !q.context) ||
            (sign && (!q.randomness || q.randomness_size < 32)))
            return PQC_ERROR_BUFFER_SIZE;
    }
    const size_t messageStride = align32(messageBytes), contextStride = align32(contextBytes),
                 signatureStride = align32(shape.signatureBytes);
    const size_t msg = 0, ctx = msg + count * messageStride, key = ctx + count * contextStride;
    const size_t sig = key + count * keyBytes, rng = sig + count * signatureStride,
                 status = rng + count * 32;
    const size_t total = status + count * 512,
                 workBytes = count * ascend_pqc::kMldsaFlowWorkspaceBytes;
    if (!Check(aclrtSetCurrentContext(context), "set batch context"))
        return PQC_ERROR_CRYPTO;
    if (!stream_) {
        int32_t deviceId = 0;
        int64_t available = cores;
        if (!Check(aclrtGetDevice(&deviceId), "get batch device") ||
            !Check(aclrtGetDeviceInfo(deviceId, ACL_DEV_ATTR_VECTOR_CORE_NUM, &available),
                   "query batch AIVs") ||
            available < 1 || available > 2048)
            return PQC_ERROR_CRYPTO;
        physicalAivs_ = int(available);
        if (!Check(aclrtCreateStream(&stream_), "create batch stream") ||
            !Check(aclrtCreateEvent(&begin_), "create batch begin") ||
            !Check(aclrtCreateEvent(&end_), "create batch end") ||
            !Check(aclrtMallocHost(reinterpret_cast<void**>(&tiling_), sizeof(*tiling_)),
                   "allocate batch tiling") ||
            !Check(
                aclrtMallocHost(reinterpret_cast<void**>(&matrixTiling_), sizeof(*matrixTiling_)),
                "allocate matrix tiling")) {
            Release();
            return PQC_ERROR_CRYPTO;
        }
    }
    if (total > capacity_) {
        if (device_) {
            (void) aclrtMemset(device_, capacity_, 0, capacity_);
            (void) aclrtFree(device_);
            device_ = nullptr;
        }
        if (host_) {
            wipe(host_, capacity_);
            (void) aclrtFreeHost(host_);
            host_ = nullptr;
        }
        capacity_ = total;
        if (!Check(aclrtMalloc(&device_, total, ACL_MEM_MALLOC_NORMAL_ONLY),
                   "allocate batch records") ||
            !Check(aclrtMallocHost(reinterpret_cast<void**>(&host_), total),
                   "allocate pinned batch records")) {
            Release();
            return PQC_ERROR_CRYPTO;
        }
        std::memset(host_, 0, total);
    }
    if (workBytes > workspaceCapacity_) {
        if (workspace_) {
            (void) aclrtMemset(workspace_, workspaceCapacity_, 0, workspaceCapacity_);
            (void) aclrtFree(workspace_);
            workspace_ = nullptr;
        }
        workspaceCapacity_ = workBytes;
        if (!Check(aclrtMalloc(&workspace_, workBytes, ACL_MEM_MALLOC_NORMAL_ONLY),
                   "allocate batch workspace")) {
            Release();
            return PQC_ERROR_CRYPTO;
        }
        if (!Check(aclrtMemset(workspace_, workBytes, 0, workBytes),
                   "initialize new batch workspace")) {
            Release();
            return PQC_ERROR_CRYPTO;
        }
    }
    for (size_t i = 0; i < count; ++i) {
        auto& q = items[i];
        reinterpret_cast<int32_t*>(host_ + status + i * 512)[0] = 0x7fffffff;
        if (messageBytes)
            std::memcpy(host_ + msg + i * messageStride, q.message, messageBytes);
        if (contextBytes)
            std::memcpy(host_ + ctx + i * contextStride, q.context, contextBytes);
        std::memcpy(host_ + key + i * keyBytes, q.key, keyBytes);
        if (sign)
            std::memcpy(host_ + rng + i * 32, q.randomness, 32);
        else
            std::memcpy(host_ + sig + i * signatureStride, q.signature, shape.signatureBytes);
    }
    shape.operation = int(sign ? ascend_pqc::MldsaFlowOperation::SignIndependent
                               : ascend_pqc::MldsaFlowOperation::VerifyIndependent);
    shape.messageBytes = int(messageBytes);
    shape.contextBytes = int(contextBytes);
    shape.coreCount = int(count);
    shape.profile = 0;
    const char* erase = std::getenv("PQC_MLDSA_BATCH_KERNEL_ERASE");
    const bool kernelErase = !erase || std::strcmp(erase, "0") != 0;
    const char* localWorkspace = std::getenv("PQC_MLDSA_BATCH_LOCAL_WORKSPACE");
    const bool local = localWorkspace ? std::strcmp(localWorkspace, "0") != 0 : count >= 56;
    shape.startAttempt = (kernelErase ? 1 : 0) | (matrixWidth ? 2 : 0) | (local ? 4 : 0);
    shape.maxAttempts = sign ? (65535 - shape.l) / shape.l : 0;
#ifdef PQC_MLDSA_VERIFY_CUBE_AVAILABLE
    if (useVerifyCube) {
        const size_t bytes = count * shape.l * 1024;
        if (bytes > verifyCapacity_) {
            if (verifyDense_) {
                (void) aclrtMemset(verifyDense_, verifyCapacity_, 0, verifyCapacity_);
                (void) aclrtFree(verifyDense_);
                verifyDense_ = nullptr;
                verifyCapacity_ = 0;
            }
            if (!Check(aclrtMalloc(&verifyDense_, bytes, ACL_MEM_MALLOC_NORMAL_ONLY),
                       "allocate Verify Cube polynomials"))
                return PQC_ERROR_CRYPTO;
            verifyCapacity_ = bytes;
        }
        const char* tileOption = std::getenv("PQC_MLDSA_VERIFY_CUBE_TILE");
        const int tile = tileOption ? std::atoi(tileOption) : 64;
        if (tile != 32 && tile != 64)
            return PQC_ERROR_INVALID_ARGUMENT;
        const int polys = int(count) * shape.l;
        if (!verifyCube_.tiling || verifyCube_.capacity < polys ||
            verifyCube_.tiling->tile != uint32_t(tile)) {
            verifyCube_.Free();
            if (!Check(verifyCube_.Init(polys, physicalAivs_ / 2, tile, 8380417),
                       "initialize Verify Cube"))
                return PQC_ERROR_CRYPTO;
        }
        shape.startAttempt |= 32768;
    }
#endif
    for (const auto& flag : {std::pair<const char*, int>{"PQC_MLDSA_BATCH_WIDE_MUL", 8},
                             {"PQC_MLDSA_BATCH_FUSED_NTT", 16},
                             {"PQC_MLDSA_BATCH_FUSED_BUTTERFLY", 32},
                             {"PQC_MLDSA_BATCH_VECTOR_NORM", 64},
                             {"PQC_MLDSA_BATCH_VECTOR_ROUND", 128},
                             {"PQC_MLDSA_BATCH_VECTOR_CODEC", 512},
                             {"PQC_MLDSA_BATCH_FUSED_SQUEEZE", 1024},
                             {"PQC_MLDSA_BATCH_FUSED_HASH", 2048},
                             {"PQC_MLDSA_BATCH_CACHED_KECCAK_TABLE", 4096}}) {
        const char* value = std::getenv(flag.first);
        const bool enabled = value ? std::strcmp(value, "0") != 0 : flag.second != 32;
        if (enabled)
            shape.startAttempt |= flag.second;
    }
    const char* prehash = std::getenv("PQC_MLDSA_BATCH_PUBLIC_KEY_HASH");
    const bool usePublicKeyHash = prehash ? std::strcmp(prehash, "0") != 0 : count >= 896;
    if (!sign && matrixWidth && usePublicKeyHash)
        shape.startAttempt |= 8192;
    if (sign && (!std::getenv("PQC_MLDSA_BATCH_SPARSE_SIGN") ||
                 std::strcmp(std::getenv("PQC_MLDSA_BATCH_SPARSE_SIGN"), "0") != 0))
        shape.startAttempt |= 16384;
    *tiling_ = shape;
    *matrixTiling_ = shape;
    matrixTiling_->profile = matrixWidth;
    matrixTiling_->startAttempt = physicalAivs_;
    matrixTiling_->messageBytes = (shape.startAttempt & 8192) != 0;
    const char* unpack = std::getenv("PQC_MLDSA_BATCH_MATRIX_UNPACK");
    matrixTiling_->maxAttempts = !unpack || std::strcmp(unpack, "0") != 0;
    auto* device = static_cast<uint8_t*>(device_);
    // Sign produces the signature region; upload only inputs and sentinel status.
    bool ok =
        sign
            ? (Check(aclrtMemcpyAsync(device_, sig, host_, sig, ACL_MEMCPY_HOST_TO_DEVICE, stream_),
                     "upload signing keys/messages") &&
               Check(aclrtMemcpyAsync(device + rng,
                                      total - rng,
                                      host_ + rng,
                                      total - rng,
                                      ACL_MEMCPY_HOST_TO_DEVICE,
                                      stream_),
                     "upload randomness/status"))
            : Check(aclrtMemcpyAsync(
                        device_, total, host_, total, ACL_MEMCPY_HOST_TO_DEVICE, stream_),
                    "upload batch records");
    if (ok)
        ok = Check(aclrtRecordEvent(begin_, stream_), "record batch begin");
    if (ok && matrixWidth)
        ok = Check(ACLRT_LAUNCH_KERNEL(mldsa_matrix_batch)(
                       physicalAivs_, stream_, device + key, workspace_, matrixTiling_),
                   "expand batch matrices");
#ifdef PQC_MLDSA_VERIFY_CUBE_AVAILABLE
    if (ok && useVerifyCube)
        ok = Check(ACLRT_LAUNCH_KERNEL(mldsa_verify_cube_bridge)(
                       physicalAivs_, stream_, device + sig, verifyDense_, workspace_, tiling_, 0),
                   "decode Verify Cube polynomials") &&
             Check(verifyCube_.Transform(
                       stream_, verifyDense_, verifyDense_, int(count) * shape.l, 0, 0, 4),
                   "transform Verify Cube polynomials") &&
             Check(ACLRT_LAUNCH_KERNEL(mldsa_verify_cube_bridge)(
                       physicalAivs_, stream_, device + sig, verifyDense_, workspace_, tiling_, 1),
                   "publish Verify Cube polynomials");
#endif
    if (ok)
        ok = Check(ACLRT_LAUNCH_KERNEL(mldsa_flow_independent_batch)(int(count),
                                                                     stream_,
                                                                     device + msg,
                                                                     device + ctx,
                                                                     device + key,
                                                                     device + sig,
                                                                     device + rng,
                                                                     workspace_,
                                                                     roots,
                                                                     device + status,
                                                                     tiling_),
                   "launch independent batch") &&
             Check(aclrtRecordEvent(end_, stream_), "record batch end");
    if (ok && sign &&
        !Check(aclrtMemcpyAsync(host_ + sig,
                                count * signatureStride,
                                device + sig,
                                count * signatureStride,
                                ACL_MEMCPY_DEVICE_TO_HOST,
                                stream_),
               "download batch signatures"))
        ok = false;
    if (ok && !Check(aclrtMemcpyAsync(host_ + status,
                                      count * 512,
                                      device + status,
                                      count * 512,
                                      ACL_MEMCPY_DEVICE_TO_HOST,
                                      stream_),
                     "download batch status"))
        ok = false;
    if (!Check(PqcEraseDevice(device_, total, stream_, physicalAivs_), "erase batch records"))
        ok = false;
#ifdef PQC_MLDSA_VERIFY_CUBE_AVAILABLE
    if (useVerifyCube &&
        !Check(PqcEraseDevice(verifyDense_, count * shape.l * 1024, stream_, physicalAivs_),
               "erase Verify Cube polynomials"))
        ok = false;
#endif
    if (!kernelErase && !Check(PqcEraseDevice(workspace_, workBytes, stream_, physicalAivs_),
                               "erase batch workspace"))
        ok = false;
    bool inputErased = false;
    // begin_ follows H2D. Its completion permits CPU erasure of input-only
    // pinned ranges while the queued NPU work and output DMA continue.
    if (ok) {
        if (Check(aclrtSynchronizeEvent(begin_), "wait batch input upload")) {
            wipe(host_, sig);
            wipe(host_ + rng, status - rng);
            inputErased = true;
        } else
            ok = false;
    }
    if (!Check(aclrtSynchronizeStream(stream_), "synchronize independent batch"))
        ok = false;
    float ms = 0;
    if (ok && !Check(aclrtEventElapsedTime(&ms, begin_, end_), "batch event elapsed time"))
        ok = false;
    if (ok) {
        deviceUs_ = ms * 1000.;
        aivs_ = std::min(int(count), physicalAivs_);
        for (size_t i = 0; i < count; ++i) {
            auto& q = items[i];
            const auto* result = reinterpret_cast<const int32_t*>(host_ + status + i * 512);
            q.status = result[0] == 0 ? PQC_SUCCESS : (sign ? PQC_ERROR_CRYPTO : PQC_ERROR_VERIFY);
            q.attempts = result[1];
            if (sign && q.status == 0)
                std::memcpy(q.signature, host_ + sig + i * signatureStride, shape.signatureBytes);
        }
    }
    if (inputErased) {
        wipe(host_ + sig, rng - sig);
        wipe(host_ + status, total - status);
    } else
        wipe(host_, total);
    return ok ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}
