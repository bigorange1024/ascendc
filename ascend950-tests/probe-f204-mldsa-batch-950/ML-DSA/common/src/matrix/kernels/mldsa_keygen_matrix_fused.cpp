/**
 * ML-DSA KeyGen 融合矩阵核：采样与矩阵相关步骤合并，减少 KeyGen 批路径 launch 次数。
 */
#ifdef PQC_DSA_KEYGEN_PERMUTATION_MODE
#undef PQC_BATCH_PERMUTATION_MODE
#define PQC_BATCH_PERMUTATION_MODE PQC_DSA_KEYGEN_PERMUTATION_MODE
#endif
#include "mldsa_matrix_sampling_vf.hpp"
#include "batch_permutation.hpp"
#include "mldsa_arithmetic_vf.hpp"
#include "mldsa_matrix_row_dot_vf.hpp"

#ifndef PQC_DSA_MATRIX_DIRECT_ROWS
#define PQC_DSA_MATRIX_DIRECT_ROWS 0
#endif
#ifndef PQC_DSA_MATRIX_ROW_DOT
#define PQC_DSA_MATRIX_ROW_DOT 0
#endif
#if PQC_DSA_MATRIX_DIRECT_ROWS && PQC_MATRIX_POLY_LAYOUT != 3
#error "Direct KeyGen rows require padded stream-major layout 3"
#endif
#if PQC_DSA_MATRIX_ROW_DOT && !PQC_DSA_MATRIX_DIRECT_ROWS
#error "Row-dot candidate requires direct rows"
#endif

#ifndef PQC_MATRIX_SCALAR_OPT
#define PQC_MATRIX_SCALAR_OPT 0
#endif
#if !PQC_MATRIX_SCALAR_OPT
#pragma clang optimize off
#endif
template <bool CompactRows>
__aicore__ inline void
MldsaKeygenMatrixFusedImpl(GM_ADDR keys, GM_ADDR workspace, PqcMldsaFlowTiling t) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    using namespace ascend_pqc;
    constexpr bool directRows = CompactRows && PQC_DSA_MATRIX_DIRECT_ROWS;
    const uint32_t workspaceStride = kMldsaKeygenWorkspaceBytes;
    const uint32_t matrixOffset = kMldsaKeygenMatrixOffset;
    const uint32_t width = CompactRows ? (t.profile / t.l ? t.profile / t.l : 1) * t.l : t.profile,
                   perRequest = t.k * t.l;
    const uint32_t tasks = t.coreCount * perRequest, groups = (tasks + width - 1) / width;
    const uint32_t keyStride = workspaceStride;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stateBuf, tempBuf, rcBuf, seedBuf, polyBuf,
        candidateBuf, cursorBuf, transposeBuf, preconBuf;
    pipe.InitBuffer(stateBuf, 12800);
    pipe.InitBuffer(tempBuf, PQC_BATCH_TEMP_WORDS * 4);
    pipe.InitBuffer(rcBuf, 512);
    pipe.InitBuffer(seedBuf, PQC_MATRIX_VECTOR_INIT ? 160 : 32);
    pipe.InitBuffer(polyBuf, kMatrixPolyWords * 4);
    pipe.InitBuffer(candidateBuf, CompactRows ? 16384 : 1024);
    pipe.InitBuffer(preconBuf, CompactRows ? 16384 : 32);
    pipe.InitBuffer(cursorBuf, 256);
    pipe.InitBuffer(transposeBuf, directRows ? 32 : width * 1024);
    auto state = stateBuf.Get<uint32_t>(), temp = tempBuf.Get<uint32_t>(),
         rc = rcBuf.Get<uint32_t>();
#pragma nounroll
    for (uint32_t r = 0; r < 24; ++r) {
        rc.SetValue(2 * r, uint32_t(sha3::RoundConstants[r]));
        rc.SetValue(2 * r + 1, uint32_t(sha3::RoundConstants[r] >> 32));
    }
#pragma nounroll
    for (uint32_t group = AscendC::GetBlockIdx(); group < groups; group += t.startAttempt) {
        const uint32_t start = group * width,
                       active = tasks - start < width ? tasks - start : width;
        AscendC::Duplicate(state, 0U, 3200);
        AscendC::PipeBarrier<PIPE_ALL>();
#if PQC_MATRIX_VECTOR_INIT
        const uint32_t firstRequest = start / perRequest;
        const uint32_t requestCount = (start % perRequest + active + perRequest - 1) / perRequest;
#pragma nounroll
        for (uint32_t r = 0; r < requestCount; ++r) {
            AscendC::GlobalTensor<uint32_t> rho;
            rho.SetGlobalBuffer((__gm__ uint32_t*) (keys + uint64_t(firstRequest + r) * keyStride));
            AscendC::DataCopy(seedBuf.Get<uint32_t>()[r * 8], rho, 8);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        asc_vf_call<PqcMatrixSeedInit>((__ubuf__ uint32_t*) state.GetPhyAddr(),
                                       (__ubuf__ uint32_t*) seedBuf.Get<uint32_t>().GetPhyAddr(),
                                       start % perRequest,
                                       perRequest,
                                       t.l,
                                       active,
                                       false);
        AscendC::PipeBarrier<PIPE_ALL>();
#else
        int cached = -1;
#pragma nounroll
        for (uint32_t s = 0; s < active; ++s) {
            const uint32_t request = (start + s) / perRequest, task = (start + s) % perRequest;
            if (cached != int(request)) {
                AscendC::GlobalTensor<uint32_t> rho;
                rho.SetGlobalBuffer(
                    reinterpret_cast<__gm__ uint32_t*>(keys + uint64_t(request) * keyStride), 8);
                AscendC::DataCopy(seedBuf.Get<uint32_t>(), rho, 8);
                AscendC::PipeBarrier<PIPE_ALL>();
                cached = request;
            }
#pragma nounroll
            for (uint32_t word = 0; word < 8; ++word)
                state.SetValue(word * 64 + s, seedBuf.Get<uint32_t>().GetValue(word));
            state.SetValue(8 * 64 + s, (task % t.l) | ((task / t.l) << 8) | 0x1f0000U);
            state.SetValue(41 * 64 + s, 0x80000000U);
        }
#endif
        uint32_t remaining = active, sampledBlocks = 0;
        AscendC::Duplicate(cursorBuf.Get<uint32_t>(), 0U, 64);
        while (remaining) {
            AscendC::PipeBarrier<PIPE_ALL>();
            auto* a = reinterpret_cast<__ubuf__ uint32_t*>(state.GetPhyAddr());
            auto* b = reinterpret_cast<__ubuf__ uint32_t*>(temp.GetPhyAddr());
            auto* c = reinterpret_cast<__ubuf__ uint32_t*>(rc.GetPhyAddr());
            PqcBatchPermutation(a, b, c);
            AscendC::PipeBarrier<PIPE_V>();
            asc_vf_call<MatrixSampleVector>(
                a,
                reinterpret_cast<__ubuf__ uint32_t*>(polyBuf.Get<uint32_t>().GetPhyAddr()),
                reinterpret_cast<__ubuf__ uint32_t*>(cursorBuf.Get<uint32_t>().GetPhyAddr()),
                active);
            AscendC::PipeBarrier<PIPE_ALL>();
            const uint32_t checked = active & (0U - uint32_t(++sampledBlocks >= 5));
            remaining = active - checked;
#pragma nounroll
            for (uint32_t s = 0; s < checked; ++s)
                if (cursorBuf.Get<uint32_t>().GetValue(s) < 256)
                    ++remaining;
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        if constexpr (!directRows) {
            asc_vf_call<MatrixTranspose>(
                reinterpret_cast<__ubuf__ uint32_t*>(polyBuf.Get<uint32_t>().GetPhyAddr()),
                reinterpret_cast<__ubuf__ uint32_t*>(transposeBuf.Get<uint32_t>().GetPhyAddr()),
                active);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        if constexpr (CompactRows) {
            // Complete rows stay in one tile. At width 64 this is 64, 60,
            // or 63 SHAKE states, and at most 16 cached S1 polynomials.
            const uint32_t firstRequest = start / perRequest;
            const uint32_t requestCount =
                (start % perRequest + active + perRequest - 1) / perRequest;
#pragma nounroll
            for (uint32_t r = 0; r < requestCount; ++r) {
                AscendC::GlobalTensor<int32_t> s1;
                s1.SetGlobalBuffer((__gm__ int32_t*) (workspace +
                                                      uint64_t(firstRequest + r) * workspaceStride +
                                                      kMldsaKeygenS1Offset));
                AscendC::DataCopy(candidateBuf.Get<int32_t>()[r * t.l * 256], s1, t.l * 256);
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            asc_vf_call<MldsaPreparePreconVF>(
                (__ubuf__ uint32_t*) preconBuf.Get<uint32_t>().GetPhyAddr(),
                (__ubuf__ uint32_t*) candidateBuf.Get<uint32_t>().GetPhyAddr(),
                requestCount * t.l * 256);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
#pragma nounroll
        for (uint32_t s = 0; s < active; ++s) {
            const uint32_t request = (start + s) / perRequest, task = (start + s) % perRequest;
            if constexpr (CompactRows) {
                const uint32_t col = task % t.l, base = s - col;
                const uint32_t polyStride = directRows ? 264 : 256;
                auto data = (directRows ? polyBuf : transposeBuf).Get<int32_t>();
                if constexpr (PQC_DSA_MATRIX_ROW_DOT) {
                    if (col != 0)
                        continue;
                    auto secret =
                        candidateBuf.Get<int32_t>()[((request - start / perRequest) * t.l) * 256];
                    asc_vf_call<MldsaMatrixRowDotVF>(
                        (__ubuf__ int32_t*) data[s * polyStride].GetPhyAddr(),
                        (__ubuf__ int32_t*) secret.GetPhyAddr(),
                        (__ubuf__ uint32_t*) preconBuf
                            .Get<uint32_t>()[((request - start / perRequest) * t.l) * 256]
                            .GetPhyAddr(),
                        t.l,
                        polyStride);
                    AscendC::PipeBarrier<PIPE_ALL>();
                    AscendC::GlobalTensor<int32_t> out;
                    out.SetGlobalBuffer((__gm__ int32_t*) (workspace +
                                                           uint64_t(request) * workspaceStride +
                                                           matrixOffset) +
                                        task * 256);
                    AscendC::DataCopy(out, data[s * polyStride], 256);
                    continue;
                }
                auto s1 =
                    candidateBuf.Get<int32_t>()[((request - start / perRequest) * t.l + col) * 256];
                asc_vf_call<MlDsaMulAccVF>((__ubuf__ int32_t*) data[base * polyStride].GetPhyAddr(),
                                           (__ubuf__ int32_t*) data[s * polyStride].GetPhyAddr(),
                                           (__ubuf__ int32_t*) s1.GetPhyAddr(),
                                           col == 0);
                AscendC::PipeBarrier<PIPE_ALL>();
                if (col + 1 < t.l)
                    continue;
                AscendC::GlobalTensor<int32_t> out;
                out.SetGlobalBuffer((__gm__ int32_t*) (workspace +
                                                       uint64_t(request) * workspaceStride +
                                                       matrixOffset) +
                                    (task - col) * 256);
                AscendC::DataCopy(out, data[base * polyStride], 256);
                continue;
            }
            {
                // The public matrix is consumed once in KeyGen. Multiply it
                // while still in UB instead of writing A and rereading A in
                // another kernel. S1 has already been transformed by Cube.
                AscendC::GlobalTensor<int32_t> s1;
                s1.SetGlobalBuffer((__gm__ int32_t*) (workspace +
                                                      uint64_t(request) * workspaceStride +
                                                      kMldsaKeygenS1Offset) +
                                   (task % t.l) * 256);
                AscendC::DataCopy(candidateBuf.Get<int32_t>(), s1, 256);
                AscendC::PipeBarrier<PIPE_ALL>();
                auto poly = transposeBuf.Get<int32_t>()[s * 256];
                asc_vf_call<MlDsaArithmeticVF>(
                    (__ubuf__ int32_t*) poly.GetPhyAddr(),
                    (__ubuf__ int32_t*) poly.GetPhyAddr(),
                    (__ubuf__ int32_t*) candidateBuf.Get<int32_t>().GetPhyAddr(),
                    (__ubuf__ int32_t*) candidateBuf.Get<int32_t>().GetPhyAddr(),
                    256,
                    0,
                    0);
                AscendC::PipeBarrier<PIPE_ALL>();
            }
            AscendC::GlobalTensor<int32_t> out;
            out.SetGlobalBuffer(
                reinterpret_cast<__gm__ int32_t*>(workspace + uint64_t(request) * workspaceStride +
                                                  matrixOffset) +
                    task * 256,
                256);
            AscendC::DataCopy(out, transposeBuf.Get<int32_t>()[s * 256], 256);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    {
        // Only the fused variant puts secrets in these normally public buffers.
        AscendC::Duplicate(polyBuf.Get<uint32_t>(), 0U, kMatrixPolyWords);
        AscendC::Duplicate(candidateBuf.Get<uint32_t>(), 0U, CompactRows ? 4096 : 256);
        AscendC::Duplicate(preconBuf.Get<uint32_t>(), 0U, CompactRows ? 4096 : 8);
        AscendC::Duplicate(transposeBuf.Get<uint32_t>(), 0U, directRows ? 8 : width * 256);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
#endif
}

// 【设备入口】mldsa_keygen_matrix_batch_fused — 950 批处理 launch 目标；分核/参数见文件头与
// tiling。
extern "C" __global__ __aicore__ void mldsa_keygen_matrix_batch_fused(GM_ADDR workspace,
                                                                      PqcMldsaKeygenTiling shape) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    PqcMldsaFlowTiling t{};
    t.operation = 7;
    t.coreCount = shape.batch;
    t.profile = shape.shakeStates;
    t.startAttempt = shape.coreCount;
    t.k = shape.k;
    t.l = shape.l;
    t.maxAttempts = 3;
    MldsaKeygenMatrixFusedImpl<false>(workspace, workspace, t);
}

// 【设备入口】mldsa_keygen_matrix_batch_rows — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void mldsa_keygen_matrix_batch_rows(GM_ADDR workspace,
                                                                     PqcMldsaKeygenTiling shape) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    PqcMldsaFlowTiling t{};
    t.operation = 7;
    t.coreCount = shape.batch;
    t.profile = shape.shakeStates;
    t.startAttempt = shape.coreCount;
    t.k = shape.k;
    t.l = shape.l;
    t.maxAttempts = 3;
    MldsaKeygenMatrixFusedImpl<true>(workspace, workspace, t);
}
