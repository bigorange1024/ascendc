/**
 * ML-KEM 矩阵批采样设备核（SampleNTT / 展开公钥矩阵 A → HBM）。
 *
 * 流水位置：Host 在 Encaps/KeyGen/Decaps 快速路径上可先 launch 本核，再跑主 flow。
 * 并行：tasks = batch * k * k；以 profile 宽度做 SIMD 分组；GetBlockIdx 扫 group。
 * 开关：PQC_MLKEM_MATRIX_* / STRATEGY_OVERRIDE 控制尾块、分组采样、burst store。
 * 架构：仅 __NPU_ARCH__==3510（950）向量路径；其它架构为空壳/不链。
 */
#include "kernel_operator.h"
#define PQC_MLKEM_TILING_FN __aicore__ inline
#include "../include/pqc/mlkem_coefficient_tables.hpp"
#include "../include/pqc/mlkem_flow_tiling.hpp"
#include "../include/pqc/sha3_tiling.hpp"
#include "batch_permutation.hpp"
#include "keccak_single_stream.hpp"
#include "keccak_vector_pipeline.hpp"
#include "matrix_poly_layout.hpp"
#include "matrix_sample_grouped.hpp"
#include "matrix_seed_init.hpp"
#ifndef PQC_MLKEM_MATRIX_SINGLE_TAIL
#define PQC_MLKEM_MATRIX_SINGLE_TAIL 0
#endif
#ifndef PQC_MLKEM_MATRIX_BLOCK_SAMPLE
#define PQC_MLKEM_MATRIX_BLOCK_SAMPLE 0
#endif
#ifndef PQC_MLKEM_MATRIX_GROUPED_SAMPLE
#define PQC_MLKEM_MATRIX_GROUPED_SAMPLE 0
#endif
#ifndef PQC_MLKEM_MATRIX_BURST_STORE
#define PQC_MLKEM_MATRIX_BURST_STORE 0
#endif
#ifndef PQC_MLKEM_EXPERIMENTAL_SCHEDULE
#define PQC_MLKEM_EXPERIMENTAL_SCHEDULE 0
#endif
#ifndef PQC_MLKEM_MATRIX_STRATEGY_OVERRIDE
#define PQC_MLKEM_MATRIX_STRATEGY_OVERRIDE -1
#endif
#if PQC_MLKEM_MATRIX_STRATEGY_OVERRIDE < -1 || PQC_MLKEM_MATRIX_STRATEGY_OVERRIDE > 7
#error "KEM matrix strategy override must be -1 or a mask in 0..7"
#endif
#if PQC_MLKEM_MATRIX_BURST_STORE && PQC_MATRIX_POLY_LAYOUT != 3
#error "Burst matrix stores require padded stream-major layout 3"
#endif
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace {
__simd_vf__ inline void
KemMatrixRemaining(__ubuf__ uint32_t* cursors, __ubuf__ uint32_t* summary, uint32_t active) {
    using namespace AscendC::Reg;
    uint32_t n = active;
    MaskReg m = UpdateMask<uint32_t>(n), unfinished;
    RegTensor<uint32_t> count, one, zero, flags, total;
    LoadAlign(count, cursors);
    Compares<uint32_t, AscendC::CMPMODE::LT>(unfinished, count, 256U, m);
    Duplicate(one, 1U);
    Duplicate(zero, 0U);
    Select(flags, one, zero, unfinished);
    ReduceSum(total, flags, m);
    n = 1;
    m = UpdateMask<uint32_t>(n);
    StoreAlign(summary, total, m);
}
__simd_callee__ inline void KemAccept12(__ubuf__ uint32_t* poly,
                                        AscendC::Reg::RegTensor<uint32_t>& value,
                                        AscendC::Reg::RegTensor<uint32_t>& count,
                                        AscendC::Reg::RegTensor<uint32_t>& stream,
                                        AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    RegTensor<uint32_t> c, index, increment, one, zero;
    MaskReg valid, unfinished;
    Duplicate(c, 4095U);
    And(value, value, c, m);
    Compares<uint32_t, AscendC::CMPMODE::LT>(valid, value, 3329U, m);
    Compares<uint32_t, AscendC::CMPMODE::LT>(unfinished, count, 256U, m);
    And(valid, valid, unfinished, m);
    ascend_pqc::MatrixPolyIndex(index, count, stream, m);
    Scatter(poly, value, index, valid);
    Duplicate(one, 1U);
    Duplicate(zero, 0U);
    Select(increment, one, zero, valid);
    Add(count, count, increment, m);
}
__simd_vf__ inline void KemMatrixSample(__ubuf__ uint32_t* state,
                                        __ubuf__ uint32_t* poly,
                                        __ubuf__ uint32_t* cursors,
                                        uint32_t active,
                                        uint32_t pos) {
    using namespace AscendC::Reg;
    uint32_t n = active;
    MaskReg m = UpdateMask<uint32_t>(n);
    RegTensor<uint32_t> count, stream;
    LoadAlign(count, cursors);
    Arange((RegTensor<int32_t>&) stream, int32_t(0));

    {
        RegTensor<uint32_t> a, b, u, v;
        LoadAlign(a, state + (pos / 4) * 64);
        const int16_t shift = (pos % 4) * 8;
        ShiftRights(u, a, shift, m);
        if (shift > 8) {
            LoadAlign(b, state + (pos / 4 + 1) * 64);
            ShiftLefts(v, b, int16_t(32 - shift), m);
            Or(u, u, v, m);
        }
        a = u;
        KemAccept12(poly, a, count, stream, m);
        ShiftRights(a, u, int16_t(12), m);
        KemAccept12(poly, a, count, stream, m);
    }
    StoreAlign(cursors, count, m);
}
__simd_vf__ inline void
KemMatrixTranspose(__ubuf__ uint32_t* source, __ubuf__ uint32_t* dest, uint32_t active) {
    ascend_pqc::MatrixPolyTransposeBody(source, dest, active);
}
__simd_vf__ inline void KemMatrixSampleBlock(__ubuf__ uint32_t* state,
                                             __ubuf__ uint32_t* poly,
                                             __ubuf__ uint32_t* cursors,
                                             uint32_t active) {
    using namespace AscendC::Reg;
    uint32_t n = active;
    MaskReg m = UpdateMask<uint32_t>(n);
    RegTensor<uint32_t> count, stream;
    LoadAlign(count, cursors);
    Arange((RegTensor<int32_t>&) stream, int32_t(0));
#pragma nounroll
    for (uint16_t pos = 0; pos < 168; pos += 3) {
        RegTensor<uint32_t> a, b, u, v;
        LoadAlign(a, state + (pos / 4) * 64);
        const int16_t shift = (pos % 4) * 8;
        ShiftRights(u, a, shift, m);
        if (shift > 8) {
            LoadAlign(b, state + (pos / 4 + 1) * 64);
            ShiftLefts(v, b, int16_t(32 - shift), m);
            Or(u, u, v, m);
        }
        a = u;
        KemAccept12(poly, a, count, stream, m);
        ShiftRights(a, u, int16_t(12), m);
        KemAccept12(poly, a, count, stream, m);
    }
    StoreAlign(cursors, count, m);
}
} // namespace
#endif
// Keep scalar scheduling out of aggressive VF inlining/unrolling. Vector
// functions above remain optimized; this avoids CANN branch-range expansion.
#pragma clang optimize off
// 【设备入口】按 tiling.batch 展开公钥矩阵 A；blockDim 通常取物理 AIV 数。
extern "C" __global__ __aicore__ void
mlkem_matrix_batch(GM_ADDR input, GM_ADDR matrix, GM_ADDR tables, PqcMlkemFlowTiling t) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    if ASCEND_IS_AIC {
        return;
    }
    if ((t.operation & 255) == 1)
        return; // Matrix is produced and consumed inside Encaps main.
    using namespace ascend_pqc;
    using namespace pqc_mlkem_flow;
    (void) tables;
    const uint32_t k = t.parameterSet == 512   ? 2
                       : t.parameterSet == 768 ? 3
                                               : 4,
                   per = k * k, op = t.operation & 255;
    const uint32_t stride = InputStride(t.parameterSet, op), tasks = t.batch * per,
                   groups = (tasks + 63) / 64;
#if PQC_MLKEM_MATRIX_STRATEGY_OVERRIDE >= 0
    const uint32_t strategy = PQC_MLKEM_MATRIX_STRATEGY_OVERRIDE;
#else
    const uint32_t strategy = PQC_MLKEM_EXPERIMENTAL_SCHEDULE ? (uint32_t(t.blocks) >> 16) : 0;
#endif
    const uint32_t physicalBlocks =
        PQC_MLKEM_EXPERIMENTAL_SCHEDULE ? (uint32_t(t.blocks) & 65535U) : uint32_t(t.blocks);
    // Layout 3 is already stream-major; no transpose storage is accessed.
    const uint32_t transposeBytes = (PQC_MATRIX_POLY_LAYOUT == 3 && (strategy & 2)) ? 32 : 65536;
    const uint32_t seedOffset = op == 1 ? 64 + 384 * k : 384 * k + 384 * k;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stateBuf, tempBuf, rcBuf, seedBuf, polyBuf,
        cursorBuf, transposeBuf, singleTableBuf;
    pipe.InitBuffer(stateBuf, 12800);
    pipe.InitBuffer(tempBuf, PQC_BATCH_TEMP_WORDS * 4);
    pipe.InitBuffer(rcBuf, 512);
    pipe.InitBuffer(seedBuf, PQC_MATRIX_VECTOR_INIT ? 576 : 64);
    pipe.InitBuffer(polyBuf, ascend_pqc::kMatrixPolyWords * 4);
    pipe.InitBuffer(cursorBuf, 256);
    pipe.InitBuffer(transposeBuf, transposeBytes);
#if PQC_MLKEM_MATRIX_SINGLE_TAIL
    pipe.InitBuffer(singleTableBuf, ascend_pqc::kKeccakSingleTableWords * 4);
    AscendC::GlobalTensor<uint32_t> singleTableGm;
    singleTableGm.SetGlobalBuffer((__gm__ uint32_t*) tables + pqc_mlkem_coeff::kKeccakOffset);
    AscendC::DataCopy(
        singleTableBuf.Get<uint32_t>(), singleTableGm, ascend_pqc::kKeccakSingleTableWords);
    AscendC::PipeBarrier<PIPE_ALL>();
#endif
    auto state = stateBuf.Get<uint32_t>(), temp = tempBuf.Get<uint32_t>(),
         rc = rcBuf.Get<uint32_t>();

#pragma nounroll
    for (uint32_t r = 0; r < 24; ++r) {
        rc.SetValue(2 * r, uint32_t(sha3::RoundConstants[r]));
        rc.SetValue(2 * r + 1, uint32_t(sha3::RoundConstants[r] >> 32));
    }

#pragma nounroll
    for (uint32_t group = AscendC::GetBlockIdx(); group < groups; group += physicalBlocks) {
        const uint32_t start = group * 64, active = tasks - start < 64 ? tasks - start : 64;
        AscendC::Duplicate(state, 0U, 3200);
        AscendC::PipeBarrier<PIPE_ALL>();
#if PQC_MATRIX_VECTOR_INIT
        const uint32_t firstRequest = start / per,
                       requestCount = (start % per + active + per - 1) / per;
#pragma nounroll
        for (uint32_t r = 0; r < requestCount; ++r) {
            AscendC::GlobalTensor<uint32_t> rho;
            const uint32_t req = firstRequest + r;
            const GM_ADDR origin =
                op == 0
                    ? matrix + uint64_t(t.batch) * MatrixStride(t.parameterSet) + uint64_t(req) * 32
                    : input + uint64_t(req) * stride + seedOffset;
            rho.SetGlobalBuffer((__gm__ uint32_t*) origin);
            AscendC::DataCopy(seedBuf.Get<uint32_t>()[r * 8], rho, 8);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        asc_vf_call<ascend_pqc::PqcMatrixSeedInit>(
            (__ubuf__ uint32_t*) state.GetPhyAddr(),
            (__ubuf__ uint32_t*) seedBuf.Get<uint32_t>().GetPhyAddr(),
            start % per,
            per,
            k,
            active,
            true);
        AscendC::PipeBarrier<PIPE_ALL>();
#else
        int cached = -1;

#pragma nounroll
        for (uint32_t s = 0; s < active; ++s) {
            const uint32_t req = (start + s) / per, task = (start + s) % per;
            if (cached != int(req)) {
                AscendC::GlobalTensor<uint32_t> in;
                const GM_ADDR origin =
                    op == 0 ? matrix + uint64_t(t.batch) * MatrixStride(t.parameterSet) +
                                  uint64_t(req) * 32
                            : input + uint64_t(req) * stride + seedOffset;
                in.SetGlobalBuffer((__gm__ uint32_t*) origin);
                AscendC::DataCopy(seedBuf.Get<uint32_t>(), in, 8);
                AscendC::PipeBarrier<PIPE_ALL>();
                cached = req;
            }

#pragma nounroll
            for (uint32_t word = 0; word < 8; ++word)
                state.SetValue(word * 64 + s, seedBuf.Get<uint32_t>().GetValue(word));
            state.SetValue(8 * 64 + s, (task / k) | ((task % k) << 8) | 0x1f0000U);
            state.SetValue(41 * 64 + s, 0x80000000U);
        }
#endif
        AscendC::Duplicate(cursorBuf.Get<uint32_t>(), 0U, 64);
        uint32_t remaining = active, rounds = 0;
        while (remaining) {
            AscendC::PipeBarrier<PIPE_ALL>();
            auto* a = (__ubuf__ uint32_t*) state.GetPhyAddr();
            auto* b = (__ubuf__ uint32_t*) temp.GetPhyAddr();
            auto* c = (__ubuf__ uint32_t*) rc.GetPhyAddr();

#if PQC_MLKEM_MATRIX_SINGLE_TAIL
            if (rounds >= 3 && remaining <= PQC_MLKEM_MATRIX_SINGLE_TAIL) {
#pragma nounroll
                for (uint32_t s = 0; s < active; ++s)
                    if (cursorBuf.Get<uint32_t>().GetValue(s) < 256)
                        PqcKeccakSingleStream(
                            a,
                            b,
                            (__ubuf__ uint32_t*) singleTableBuf.Get<uint32_t>().GetPhyAddr(),
                            s);
            } else
#endif
                PqcBatchPermutation(a, b, c);
            ++rounds;
#if PQC_MLKEM_MATRIX_GROUPED_SAMPLE
            asc_vf_call<ascend_pqc::KemMatrixSampleGrouped>(
                a,
                (__ubuf__ uint32_t*) polyBuf.Get<uint32_t>().GetPhyAddr(),
                (__ubuf__ uint32_t*) cursorBuf.Get<uint32_t>().GetPhyAddr(),
                active);
            AscendC::PipeBarrier<PIPE_V>();
#elif PQC_MLKEM_MATRIX_BLOCK_SAMPLE
            asc_vf_call<KemMatrixSampleBlock>(
                a,
                (__ubuf__ uint32_t*) polyBuf.Get<uint32_t>().GetPhyAddr(),
                (__ubuf__ uint32_t*) cursorBuf.Get<uint32_t>().GetPhyAddr(),
                active);
            AscendC::PipeBarrier<PIPE_V>();
#else
#pragma nounroll
            for (uint32_t pos = 0; pos < 168; pos += 3) {
                asc_vf_call<KemMatrixSample>(
                    a,
                    (__ubuf__ uint32_t*) polyBuf.Get<uint32_t>().GetPhyAddr(),
                    (__ubuf__ uint32_t*) cursorBuf.Get<uint32_t>().GetPhyAddr(),
                    active,
                    pos);
                AscendC::PipeBarrier<PIPE_V>();
            }
#endif
            // A 168-byte block contains at most 112 candidates. Two blocks
            // cannot complete 256 coefficients, independently of rejection.
            if ((strategy & 1) && rounds < 3)
                continue;
            AscendC::PipeBarrier<PIPE_ALL>();
            if (strategy & 4) {
                // The permutation scratch is dead until the next permutation.
                asc_vf_call<KemMatrixRemaining>(
                    (__ubuf__ uint32_t*) cursorBuf.Get<uint32_t>().GetPhyAddr(), b, active);
                AscendC::PipeBarrier<PIPE_ALL>();
                remaining = temp.GetValue(0);
            } else {
                remaining = 0;
#pragma nounroll
                for (uint32_t s = 0; s < active; ++s)
                    if (cursorBuf.Get<uint32_t>().GetValue(s) < 256)
                        ++remaining;
            }
        }
#if PQC_MATRIX_POLY_LAYOUT != 3
        asc_vf_call<KemMatrixTranspose>(
            (__ubuf__ uint32_t*) polyBuf.Get<uint32_t>().GetPhyAddr(),
            (__ubuf__ uint32_t*) transposeBuf.Get<uint32_t>().GetPhyAddr(),
            active);
        AscendC::PipeBarrier<PIPE_ALL>();
#endif
#if PQC_MLKEM_MATRIX_BURST_STORE
        {
            AscendC::GlobalTensor<int32_t> out;
            out.SetGlobalBuffer((__gm__ int32_t*) matrix + uint64_t(start) * 256);
            // Units are 32-byte blocks: copy 1024 B, skip the 32 B UB padding.
            AscendC::DataCopyParams cp{uint16_t(active), 32, 1, 0};
            AscendC::DataCopy(out, polyBuf.Get<int32_t>(), cp);
        }
#else
#pragma nounroll
        for (uint32_t s = 0; s < active; ++s) {
            const uint32_t req = (start + s) / per, task = (start + s) % per;
            AscendC::GlobalTensor<int32_t> out;
            out.SetGlobalBuffer((__gm__ int32_t*) matrix + uint64_t(req) * per * 256 + task * 256);
#if PQC_MATRIX_POLY_LAYOUT == 3
            AscendC::DataCopy(out, polyBuf.Get<int32_t>()[s * 264], 256);
#else
            AscendC::DataCopy(out, transposeBuf.Get<int32_t>()[s * 256], 256);
#endif
        }
#endif
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    AscendC::Duplicate(state, 0U, 3200);
    AscendC::Duplicate(temp, 0U, PQC_BATCH_TEMP_WORDS);
    AscendC::Duplicate(seedBuf.Get<uint32_t>(), 0U, PQC_MATRIX_VECTOR_INIT ? 144 : 16);
    AscendC::Duplicate(polyBuf.Get<uint32_t>(), 0U, ascend_pqc::kMatrixPolyWords);
    AscendC::Duplicate(transposeBuf.Get<uint32_t>(), 0U, transposeBytes / 4);
    AscendC::PipeBarrier<PIPE_ALL>();
#endif
}
