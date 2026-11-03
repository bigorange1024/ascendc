/**
 * ML-KEM Encaps（及同构 KeyGen 快速）设备主入口 — AIV-only 批处理核。
 *
 * 作用：对 tiling.batch 个独立请求做条带并行 Encaps 算术（NTT/basemul/编码等）。
 * 输入：GM input/output/nttTables/status + PqcMlkemFlowTiling；
 *       快速路径另含 matrix / encCache / noise tiling。
 * 分核：requestBlock = GetBlockIdx()；以 blocks*tileRequests 为步长扫 batch。
 * 注意：common/decaps 树中的同名文件多为编入用副本，以 encaps/src/main 为阅读主本。
 */
// Isolated Encaps-only entry: exact original arithmetic plus bounded caches.
#define PQC_MLKEM_FAST_KERNEL 1
#define PQC_MLKEM_DYNAMIC_BASE 0
#define PQC_MLKEM_BASE_REDUCTION 0
#include "kernel_operator.h"
#include <stddef.h>
#define PQC_ENCAPS_FN __aicore__ inline
#include "../include/pqc/mlkem_encaps_noise_tiling.hpp"
#define PQC_MLKEM_TILING_FN __aicore__ inline
#include "../include/pqc/mlkem_flow_tiling.hpp"
#include "../include/pqc/mlkem_coefficient_tables.hpp"
#include "mlkem_ntt.hpp"
#include "keccak_single.hpp"
#include "mlkem_basemul_vf.hpp"
#include "mlkem_ntt_vf.hpp"
#ifndef PQC_MLKEM_KEYGEN_HASH_PIPELINE
#define PQC_MLKEM_KEYGEN_HASH_PIPELINE 0
#endif
#if defined(PQC_MLKEM_FAST_KERNEL) && defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
#define PQC_MLKEM_USE_FAST_VF 1
#include "mlkem_codec_vf.hpp"
#include "mlkem_matrix_consume.hpp"
#if PQC_MLKEM_FUSED_DOT
#include "mlkem_matrix_dot_vf.hpp"
#endif
#endif
#define PQC_MLKEM_FN __aicore__ inline
#define PQC_MLKEM_MEM __ubuf__
#include "mlkem_encaps_vdot_core.hpp"

namespace {
using namespace pqc_mlkem_device;
struct DeviceOperators : ScalarOperators {
    AscendC::LocalTensor<int32_t> data, roots, temp, scratch;
    AscendC::LocalTensor<uint32_t> state, table;
    __ubuf__ int32_t* counters;
    bool profile;
    AscendC::LocalTensor<int32_t> coefficientTables;
    bool coefficient;
    AscendC::LocalTensor<int32_t> workspace;
    bool direct;
    AscendC::LocalTensor<int32_t> baseTables;
    bool vectorBase;
    bool packedSamplingEnabled;
    bool fusedNtt;
    __aicore__ inline bool packedSampling() const {
        return packedSamplingEnabled;
    }
    __aicore__ inline void multiply(__ubuf__ int32_t* acc,
                                    const __ubuf__ int32_t* a,
                                    const __ubuf__ int32_t* b,
                                    const __ubuf__ int32_t* baseRoots) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (vectorBase) {
            const auto origin = reinterpret_cast<uintptr_t>(workspace.GetPhyAddr());
            auto av = workspace[(reinterpret_cast<uintptr_t>(a) - origin) / 4];
            auto bv = workspace[(reinterpret_cast<uintptr_t>(b) - origin) / 4];
            auto cv = workspace[(reinterpret_cast<uintptr_t>(acc) - origin) / 4];
            auto gather = baseTables.ReinterpretCast<uint32_t>();
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::Gather(data, av, gather, 0U, 256);
            AscendC::Gather(data[256], bv, gather, 0U, 256);
            AscendC::Gather(data[512], cv, gather, 0U, 256);
            AscendC::PipeBarrier<PIPE_V>();
            ascend_pqc::MlKemBaseMulReg(
                reinterpret_cast<__ubuf__ int32_t*>(data.GetPhyAddr()),
                reinterpret_cast<__ubuf__ int32_t*>(data[256].GetPhyAddr()),
                reinterpret_cast<__ubuf__ int32_t*>(baseTables[512].GetPhyAddr()),
                reinterpret_cast<__ubuf__ int32_t*>(data[512].GetPhyAddr()));
            AscendC::PipeBarrier<PIPE_V>();
            AscendC::Gather(cv, data[512], gather[256], 0U, 256);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        muladd(acc, a, b, baseRoots);
    }
    __aicore__ inline void transform(__ubuf__ int32_t* a, bool inverse) {
        int64_t begin = profile ? AscendC::GetSystemCycle() : 0;
        if (coefficient) {
            if (direct) {
                // Workspace polynomials are 32-byte aligned. Transform them
                // in place instead of scalar-copying 256 coefficients twice.
                const uint32_t offset = (reinterpret_cast<uintptr_t>(a) -
                                         reinterpret_cast<uintptr_t>(workspace.GetPhyAddr())) /
                                        sizeof(int32_t);
                auto polynomial = workspace[offset];
                AscendC::PipeBarrier<PIPE_ALL>();
                bool reduced = false;
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
                if (fusedNtt) {
                    ascend_pqc::MlKemNttVF(
                        a, (__ubuf__ int32_t*) coefficientTables.GetPhyAddr(), inverse);
                    reduced = true;
                } else
#endif
                    ascend_pqc::MlKemCoefficientNtt(
                        polynomial, data[1024], temp, scratch, coefficientTables, inverse);
                if (!reduced) {
                    ascend_pqc::MlKemBarrett(polynomial, polynomial, scratch, 256);
                    ascend_pqc::CanonicalizeSigned(polynomial, scratch, temp, 3329, 256);
                }
                AscendC::PipeBarrier<PIPE_ALL>();
                if (profile) {
                    counters[inverse ? 4 : 3] += int32_t(AscendC::GetSystemCycle() - begin);
                    ++counters[inverse ? 7 : 6];
                }
                return;
            }
            // Scalar core uses UB pointers; copy to the aligned math tensor.
            for (int i = 0; i < 256; ++i)
                data.SetValue(i, a[i]);
            AscendC::PipeBarrier<PIPE_ALL>();
            ascend_pqc::MlKemCoefficientNtt(
                data, data[1024], temp, scratch, coefficientTables, inverse);
            AscendC::PipeBarrier<PIPE_ALL>();
            for (int i = 0; i < 256; ++i)
                a[i] = mod(data.GetValue(i));
            if (profile) {
                counters[inverse ? 4 : 3] += int32_t(AscendC::GetSystemCycle() - begin);
                ++counters[inverse ? 7 : 6];
            }
            return;
        }
        // Eight interleaved lanes keep even the len=2 butterfly addresses
        // aligned to a 32-byte vector block. Lane zero carries this request.
        AscendC::Duplicate(data, 0, 256 * 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < 256; ++i)
            data.SetValue(i * 8, a[i]);
        AscendC::PipeBarrier<PIPE_ALL>();
        if (inverse) {
            ascend_pqc::MlKemInverseNtt(data, roots, 8, temp, scratch);
            // The existing native inverse is invNTT-to-Montgomery. The flow
            // uses canonical, ordinary field elements, so remove its R factor.
            ascend_pqc::MlKemFqMul(data, data, 1, scratch, 256 * 8);
        } else
            ascend_pqc::MlKemForwardNtt(data, roots, 8, temp, scratch);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < 256; ++i)
            a[i] = mod(data.GetValue(i * 8));
        if (profile) {
            counters[inverse ? 4 : 3] += int32_t(AscendC::GetSystemCycle() - begin);
            ++counters[inverse ? 7 : 6];
        }
    }
    __aicore__ inline void permute(Lane a[25]) {
        int64_t begin = profile ? AscendC::GetSystemCycle() : 0;
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        for (int i = 0; i < 25; ++i) {
            state.SetValue(2 * i, a[i].lo);
            state.SetValue(2 * i + 1, a[i].hi);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        ascend_pqc::KeccakSinglePermutation(
            reinterpret_cast<__ubuf__ uint32_t*>(state.GetPhyAddr()),
            reinterpret_cast<__ubuf__ uint32_t*>(table.GetPhyAddr()));
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < 25; ++i) {
            a[i].lo = state.GetValue(2 * i);
            a[i].hi = state.GetValue(2 * i + 1);
        }
#else
        permutation(a);
#endif
        if (profile) {
            counters[2] += int32_t(AscendC::GetSystemCycle() - begin);
            ++counters[5];
        }
    }
};
#ifdef PQC_MLKEM_USE_FAST_VF
// 顺序固定：先 DeviceFastOperators，再 DeviceEncapsOperators（勿 clang-format 重排）。
#include "mlkem_fast_operators.hpp"
#include "mlkem_encaps_vdot_operators.hpp"
#endif
} // namespace

// 【设备入口】mlkem_encaps_noise_main — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void mlkem_encaps_noise_main(GM_ADDR input,
                                                              GM_ADDR output,
                                                              GM_ADDR nttTables,
                                                              GM_ADDR status,
                                                              PqcMlkemFlowTiling tiling
#ifdef PQC_MLKEM_FAST_KERNEL
                                                              ,
                                                              GM_ADDR matrix,
                                                              GM_ADDR encCache,
                                                              PqcMlkemEncapsNoiseTiling encTiling
#endif
) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if ASCEND_IS_AIC {
        return;
    }
    const int requestBlock = AscendC::GetBlockIdx();
    if (requestBlock >= tiling.batch)
        return;
    using namespace pqc_mlkem_flow;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> workBuf, mathBuf, keccakBuf, statusBuf,
        coefficientBuf, baseBuf;
    constexpr uint32_t workBytes = (sizeof(Workspace) + 31U) & ~31U;
    pipe.InitBuffer(workBuf, workBytes);
    pipe.InitBuffer(mathBuf, 1024 * 8 * 4 + pqc_mlkem_coeff::kNttWords * 4);
    pipe.InitBuffer(statusBuf, 32);
    // The sampled matrix aliases the arithmetic/table storage between tile phases.
    pipe.InitBuffer(baseBuf, 640 * 4);
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    pipe.InitBuffer(keccakBuf, (ascend_pqc::kKeccakSingleTableWords + 64) * 4);
#else
    pipe.InitBuffer(keccakBuf, 256);
#endif
    auto ub = workBuf.Get<uint8_t>();
    auto* w = reinterpret_cast<__ubuf__ Workspace*>(ub.GetPhyAddr());
    AscendC::GlobalTensor<uint8_t> in, out;
    AscendC::GlobalTensor<int32_t> result;
    auto math = mathBuf.Get<int32_t>();
    auto statusUb = statusBuf.Get<int32_t>();
    const bool profile = (tiling.operation & 256) != 0;
    const int operation = tiling.operation & 255;
    const bool compact = (tiling.operation & 1024) != 0;
    const int pkBytes = PublicKeyBytes(tiling.parameterSet),
              skBytes = SecretKeyBytes(tiling.parameterSet),
              ctBytes = CiphertextBytes(tiling.parameterSet);
    const int inputStride = compact ? InputStride(tiling.parameterSet, operation) : kBufferBytes;
    const int outputStride = compact ? OutputStride(tiling.parameterSet, operation) : kBufferBytes;
    const bool coefficient = (tiling.operation & 512) != 0;
    DeviceOperators baseOps{{},
                            math,
                            math[256 * 8],
                            math[512 * 8],
                            math[768 * 8],
                            keccakBuf.Get<uint32_t>(),
                            keccakBuf.Get<uint32_t>()[64],
                            reinterpret_cast<__ubuf__ int32_t*>(statusUb.GetPhyAddr()),
                            profile,
                            mathBuf.Get<int32_t>()[8192],
                            coefficient,
                            ub.ReinterpretCast<int32_t>(),
                            (tiling.operation & 2048) != 0,
                            baseBuf.Get<int32_t>(),
                            (tiling.operation & 4096) != 0,
                            (tiling.operation & 8192) != 0,
                            (tiling.operation & 16384) != 0};
#ifdef PQC_MLKEM_USE_FAST_VF
    AscendC::TBuf<AscendC::TPosition::VECCALC> hashInputBuf, hashOutputBuf;
    pipe.InitBuffer(hashInputBuf, 2048);
    pipe.InitBuffer(hashOutputBuf, 1024);
#if PQC_MLKEM_FUSED_DOT
    const uint32_t mk = tiling.parameterSet == 512   ? 2
                        : tiling.parameterSet == 768 ? 3
                                                     : 4,
                   tileRequests = 64 / (mk * mk), localWords = tileRequests * mk * 256;
    AscendC::TBuf<AscendC::TPosition::VECCALC> matrixLocalBuf;
    pipe.InitBuffer(matrixLocalBuf, localWords * 4);
#endif
    DeviceFastOperators fastOps{baseOps,
                                hashInputBuf.Get<uint8_t>(),
                                hashOutputBuf.Get<uint8_t>(),
                                (tiling.operation & 32768) != 0,
                                (tiling.operation & 65536) != 0,
                                (tiling.operation & 131072) != 0,
                                (tiling.operation & 262144) != 0};
    DeviceEncapsOperators ops{};
    static_cast<DeviceFastOperators&>(ops) = fastOps;
    ops.encCache = encCache;
    ops.enc = encTiling;
    ops.rBase = w->r[0];
    const bool encValid =
        pqc_mlkem_encnoise::Valid(encTiling) &&
        encTiling.parameter == uint32_t(tiling.parameterSet) &&
        encTiling.batch == uint32_t(tiling.batch) && encTiling.blocks == uint32_t(tiling.blocks) &&
        operation == 1 && compact && (tiling.operation & 1048576) &&
        (tiling.operation & 33554432) && !(tiling.operation & (2097152 | 4194304));
    ops.baseReduction = (tiling.operation >> 23) & 3;
    AscendC::GlobalTensor<int32_t> payload;
    payload.SetGlobalBuffer((__gm__ int32_t*) nttTables, pqc_mlkem_coeff::kWords);
    const bool cachedTables = (tiling.operation & 524288) != 0;
#else
    auto ops = baseOps;
#endif
    if (ops.vectorBase) {
#ifdef PQC_MLKEM_USE_FAST_VF
        if (cachedTables)
            AscendC::DataCopy(ops.baseTables, payload[pqc_mlkem_coeff::kBaseOffset], 640);
        else
#endif
            for (int i = 0; i < 128; ++i) {
                ops.baseTables.SetValue(i, 8 * i);
                ops.baseTables.SetValue(128 + i, 8 * i + 4);
                ops.baseTables.SetValue(256 + 2 * i, 4 * i);
                ops.baseTables.SetValue(257 + 2 * i, 4 * (128 + i));
                const int root = power(17, br7(i / 2) + 1);
                ops.baseTables.SetValue(512 + i, mod((i & 1 ? -root : root) * 2285));
            }
    }
    if (coefficient) {
        AscendC::GlobalTensor<int32_t> lut;
        lut.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t*>(nttTables), pqc_mlkem_coeff::kWords);
        AscendC::DataCopy(ops.coefficientTables, lut, pqc_mlkem_coeff::kNttWords);
    }
    if (!coefficient)
        for (int i = 0; i < 128; ++i)
            ops.roots.SetValue(i, mod(power(17, br7(i)) * 2285)); // R=2^16 mod q
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    const uint32_t rcLo[24] = {
        1,      0x8082, 0x808a,     0x80008000, 0x808b,     0x80000001, 0x80008081, 0x8009,
        0x8a,   0x88,   0x80008009, 0x8000000a, 0x8000808b, 0x8b,       0x8089,     0x8003,
        0x8002, 0x80,   0x800a,     0x8000000a, 0x80008081, 0x8080,     0x80000001, 0x80008008};
    const uint32_t rcHi[24] = {0,          0,          0x80000000, 0x80000000, 0,
                               0,          0x80000000, 0x80000000, 0,          0,
                               0,          0,          0,          0x80000000, 0x80000000,
                               0x80000000, 0x80000000, 0x80000000, 0,          0x80000000,
                               0x80000000, 0x80000000, 0,          0x80000000};
#ifdef PQC_MLKEM_USE_FAST_VF
    if (cachedTables) {
        AscendC::GlobalTensor<uint32_t> kg;
        kg.SetGlobalBuffer((__gm__ uint32_t*) nttTables + pqc_mlkem_coeff::kKeccakOffset,
                           ascend_pqc::kKeccakSingleTableWords);
        AscendC::DataCopy(ops.table, kg, ascend_pqc::kKeccakSingleTableWords);
    } else
#endif
        ascend_pqc::InitKeccakSingleTables(ops.table, rcLo, rcHi);
#endif
    AscendC::PipeBarrier<PIPE_ALL>();
    ascend_pqc::KemMatrixConsume consume;
    consume.Init(pipe);
    for (uint32_t tile = requestBlock * tileRequests; tile < uint32_t(tiling.batch);
         tile += tiling.blocks * tileRequests) {
        const uint32_t tileCount = uint32_t(tiling.batch) - tile < tileRequests
                                       ? uint32_t(tiling.batch) - tile
                                       : tileRequests;
        consume.Expand(input,
                       encCache,
                       encTiling,
                       tile,
                       tileCount,
                       mathBuf.Get<uint32_t>(),
                       matrixLocalBuf.Get<int32_t>(),
                       ub.ReinterpretCast<int32_t>()[offsetof(Workspace, r) / 4],
                       ops.baseTables);
        AscendC::DataCopy(ops.coefficientTables, payload, pqc_mlkem_coeff::kNttWords);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (uint32_t request = tile; request < tile + tileCount; ++request) {
            in.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t*>(input) + request * inputStride,
                               inputStride);
            out.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t*>(output) + request * outputStride,
                                outputStride);
            result.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t*>(status) + request * 8, 8);
            auto inputUb = ub[offsetof(Workspace, input)],
                 outputUb = ub[offsetof(Workspace, output)];
            AscendC::Duplicate(ub.ReinterpretCast<uint32_t>()[offsetof(Workspace, output) / 4],
                               0U,
                               kBufferBytes / 4);
            if (!compact)
                AscendC::DataCopy(inputUb, in, kBufferBytes);
            else if (operation == 0)
                AscendC::DataCopy(inputUb[kInputCoins], in, 64);
            else if (operation == 1) {
                AscendC::DataCopy(inputUb[kInputCoins], in, 32);
                AscendC::DataCopy(inputUb[kInputPk], in[64], pkBytes);
            } else {
                AscendC::DataCopy(inputUb[kInputSk], in, skBytes);
                AscendC::DataCopy(inputUb[kInputCt], in[skBytes], ctBytes);
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::Duplicate(statusUb, 0, 8);
            AscendC::PipeBarrier<PIPE_ALL>();
            int64_t begin = profile ? AscendC::GetSystemCycle() : 0;
            int code = 3;
            if (encValid && (tiling.parameterSet == 512 || tiling.parameterSet == 768 ||
                             tiling.parameterSet == 1024)) {
                ops.request = uint32_t(request);
#ifdef PQC_MLKEM_USE_FAST_VF
                ops.matrix = (tiling.operation & 1048576)
                                 ? matrix + uint64_t(request) * MatrixStride(tiling.parameterSet)
                                 : nullptr;
                ops.matrixK = tiling.parameterSet == 512 ? 2 : tiling.parameterSet == 768 ? 3 : 4;
#if PQC_MLKEM_FUSED_DOT
                ops.matrixLocal = nullptr;
                ops.rowProducts =
                    (__ubuf__ int32_t*) matrixLocalBuf.Get<int32_t>()[(request - tile) * mk * 256]
                        .GetPhyAddr();
#endif
                ops.noise =
                    (tiling.operation & 2097152)
                        ? matrix +
                              uint64_t(tiling.batch) * (MatrixStride(tiling.parameterSet) + 64) +
                              uint64_t(request) * ops.matrixK * 2048
                        : nullptr;
                ops.noiseNtt = (tiling.operation & 4194304) != 0;
#if PQC_MLKEM_KEYGEN_HASH_PIPELINE
                ops.deferPkHash = (operation == 0) && (tiling.operation & 134217728);
                ops.cachedKeygenRho = nullptr;
                ops.cachedKeygenSigma = nullptr;
                if (operation == 0 && (tiling.operation & 268435456) &&
                    (tiling.operation & 2097152)) {
                    ops.cachedKeygenRho =
                        matrix + uint64_t(tiling.batch) * MatrixStride(tiling.parameterSet) +
                        uint64_t(request) * 32;
                    ops.cachedKeygenSigma =
                        matrix + uint64_t(tiling.batch) * (MatrixStride(tiling.parameterSet) + 32) +
                        uint64_t(request) * 32;
                }
#endif
                ops.cachedPkHash =
                    (tiling.operation & 33554432)
                        ? matrix + uint64_t(tiling.batch) * MatrixStride(tiling.parameterSet) +
                              uint64_t(request) * 32
                        : nullptr;
                ops.cachedFallback =
                    (tiling.operation & 67108864)
                        ? matrix +
                              uint64_t(tiling.batch) * (MatrixStride(tiling.parameterSet) + 32) +
                              uint64_t(request) * 32
                        : nullptr;
#endif
                Engine<decltype(ops)> engine(w, tiling.parameterSet, ops);
                if (operation == 1) {
                    if (tiling.operation & 1073741824) {
                        hash(w->hash, 32, w->input + kInputPk, pkBytes, ops);
                        hash2(w->kr, 64, w->input + kInputCoins, 32, w->hash, 32, 72, 6, ops);
                        engine.pke_encrypt(w->output + kOutputCt,
                                           w->input + kInputPk,
                                           w->input + kInputCoins,
                                           w->kr + 32);
                        ops.copyBytes(w->output + kOutputSs, w->kr, 32);
                        code = 0;
                    } else
                        code = engine.encaps(w->output + kOutputCt,
                                             w->output + kOutputSs,
                                             w->input + kInputPk,
                                             w->input + kInputCoins);
                }
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            if (profile)
                statusUb.SetValue(1, int32_t(AscendC::GetSystemCycle() - begin));
            if (!compact)
                AscendC::DataCopy(out, outputUb, kBufferBytes);
            else if (operation == 0) {
                AscendC::DataCopy(out, outputUb[kOutputPk], pkBytes);
                AscendC::DataCopy(out[pkBytes], outputUb[kOutputSk], skBytes);
            } else if (operation == 1) {
                AscendC::DataCopy(out, outputUb[kOutputCt], ctBytes);
                AscendC::DataCopy(out[ctBytes], outputUb[kOutputSs], 32);
            } else
                AscendC::DataCopy(out, outputUb[kOutputSs], 32);
            AscendC::PipeBarrier<PIPE_ALL>();
            statusUb.SetValue(0, code);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(result, statusUb, 8);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }
    consume.Erase();
    // No secret workspace crosses the launch boundary.
    AscendC::Duplicate(ub.ReinterpretCast<uint32_t>(), 0U, workBytes / 4);
    AscendC::Duplicate(math, 0, 1024 * 8);
    AscendC::Duplicate(keccakBuf.Get<uint32_t>(), 0U, 64);
#ifdef PQC_MLKEM_USE_FAST_VF
#if PQC_MLKEM_FUSED_DOT
    AscendC::Duplicate(matrixLocalBuf.Get<int32_t>(), 0, localWords);
#endif
    AscendC::Duplicate(hashInputBuf.Get<uint32_t>(), 0U, 512);
    AscendC::Duplicate(hashOutputBuf.Get<uint32_t>(), 0U, 256);
#endif
    AscendC::PipeBarrier<PIPE_ALL>();
}
