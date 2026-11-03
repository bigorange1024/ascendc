/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#pragma once
#include "../include/pqc/sha3_tiling.hpp"
#include "batch_permutation.hpp"
#include "matrix_seed_init.hpp"
#include "matrix_sample_grouped.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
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
template <uint32_t Mode = PQC_MLKEM_BASE_REDUCTION>
__simd_vf__ inline void KemPaddedDotVF(__ubuf__ int32_t* out,
                                       __ubuf__ int32_t* matrix,
                                       __ubuf__ int32_t* vector,
                                       __ubuf__ int32_t* roots,
                                       uint32_t k,
                                       uint32_t row,
                                       bool transpose) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<int32_t>();
#pragma nounroll
    for (uint16_t off = 0; off < 128; off += 64) {
        RegTensor<uint32_t> i, j;
        RegTensor<int32_t> a0, a1, b0, b1, r, p0, p1, t, u, e, o, se, so, q;
        Arange((RegTensor<int32_t>&) i, int32_t(0));
        Adds(i, i, uint32_t(off), m);
        ShiftLefts(i, i, int16_t(1), m);
        Adds(j, i, 1U, m);
        LoadAlign(r, roots + off);
        MlKemMontgomeryReg(r, m);
        MlKemCanonicalReg(r, m);
        Duplicate(se, 0);
        Duplicate(so, 0);
#pragma nounroll
        for (uint16_t col = 0; col < k; ++col) {
            auto* a = matrix + (transpose ? (col * k + row) : (row * k + col)) * 264;
            auto* b = vector + col * 256;
            Gather(a0, a, i, m);
            Gather(a1, a, j, m);
            Gather(b0, b, i, m);
            Gather(b1, b, j, m);
            Mul(p0, a0, b0, m);
            Mul(p1, a1, b1, m);
            if constexpr (Mode == 0)
                MlKemDivideReg(q, u, p1, m);
            else
                MlKemRemainderReg(u, p1, m);
            Mul(t, u, r, m);
            Add(e, p0, t, m);
            Add(se, se, e, m);
            if constexpr (Mode == 2) {
                Add(t, a0, a1, m);
                Add(o, b0, b1, m);
                Mul(o, o, t, m);
                Sub(o, o, p0, m);
                Sub(o, o, p1, m);
            } else {
                Mul(o, a0, b1, m);
                Mul(t, a1, b0, m);
                Add(o, o, t, m);
            }
            Add(so, so, o, m);
        }
        if constexpr (Mode == 0) {
            MlKemDivideReg(q, u, se, m);
            MlKemDivideReg(q, e, so, m);
        } else {
            MlKemRemainderReg(u, se, m);
            MlKemRemainderReg(e, so, m);
        }
        Scatter(out, u, i, m);
        Scatter(out, e, j, m);
    }
}
class KemMatrixConsume {
    AscendC::TBuf<AscendC::TPosition::VECCALC> sb, tb, cb, ib, counts;

public:
    __aicore__ inline void Init(AscendC::TPipe& pipe) {
        pipe.InitBuffer(sb, 12800);
        pipe.InitBuffer(tb, PQC_BATCH_TEMP_WORDS * 4);
        pipe.InitBuffer(cb, 512);
        pipe.InitBuffer(ib, 512);
        pipe.InitBuffer(counts, 256);
        for (uint32_t r = 0; r < 24; ++r) {
            cb.Get<uint32_t>().SetValue(2 * r, uint32_t(sha3::RoundConstants[r]));
            cb.Get<uint32_t>().SetValue(2 * r + 1, uint32_t(sha3::RoundConstants[r] >> 32));
        }
    }
    __aicore__ inline void Expand(GM_ADDR input,
                                  GM_ADDR cache,
                                  PqcMlkemEncapsNoiseTiling t,
                                  uint32_t first,
                                  uint32_t requests,
                                  AscendC::LocalTensor<uint32_t> poly,
                                  AscendC::LocalTensor<int32_t> result,
                                  AscendC::LocalTensor<int32_t> rhat,
                                  AscendC::LocalTensor<int32_t> roots) {
        using namespace AscendC;
        auto state = sb.Get<uint32_t>(), temp = tb.Get<uint32_t>();
        const uint32_t active = requests * t.k * t.k,
                       stride = pqc_mlkem_flow::InputStride(t.parameter, 1);
        Duplicate(state, 0U, 3200);
        Duplicate(counts.Get<uint32_t>(), 0U, 64);
        PipeBarrier<PIPE_ALL>();
        for (uint32_t r = 0; r < requests; ++r) {
            GlobalTensor<uint32_t> rho;
            rho.SetGlobalBuffer(
                (__gm__ uint32_t*) (input + uint64_t(first + r) * stride + 64 + 384 * t.k));
            DataCopy(ib.Get<uint32_t>()[r * 8], rho, 8);
        }
        PipeBarrier<PIPE_ALL>();
        asc_vf_call<PqcMatrixSeedInit>((__ubuf__ uint32_t*) state.GetPhyAddr(),
                                       (__ubuf__ uint32_t*) ib.Get<uint32_t>().GetPhyAddr(),
                                       0,
                                       t.k * t.k,
                                       t.k,
                                       active,
                                       true);
        PipeBarrier<PIPE_ALL>();
        uint32_t remaining = active, round = 0;
        while (remaining) {
            PqcBatchPermutation((__ubuf__ uint32_t*) state.GetPhyAddr(),
                                (__ubuf__ uint32_t*) temp.GetPhyAddr(),
                                (__ubuf__ uint32_t*) cb.Get<uint32_t>().GetPhyAddr());
            asc_vf_call<KemMatrixSampleGrouped>(
                (__ubuf__ uint32_t*) state.GetPhyAddr(),
                (__ubuf__ uint32_t*) poly.GetPhyAddr(),
                (__ubuf__ uint32_t*) counts.Get<uint32_t>().GetPhyAddr(),
                active);
            PipeBarrier<PIPE_ALL>();
            ++round;
            // The third block is the earliest possible completion of 256 coefficients.
            if (round < 3)
                continue;
            asc_vf_call<KemMatrixRemaining>(
                (__ubuf__ uint32_t*) counts.Get<uint32_t>().GetPhyAddr(),
                (__ubuf__ uint32_t*) temp.GetPhyAddr(),
                active);
            PipeBarrier<PIPE_ALL>();
            remaining = temp.GetValue(0);
        }
        for (uint32_t r = 0; r < requests; ++r) {
            GlobalTensor<int32_t> src;
            src.SetGlobalBuffer(
                (__gm__ int32_t*) (cache + t.rhatOffset + (uint64_t(first + r) * t.k) * 1024));
            DataCopy(rhat, src, t.k * 256);
            PipeBarrier<PIPE_ALL>();
            for (uint32_t row = 0; row < t.k; ++row) {
                asc_vf_call<KemPaddedDotVF<0>>(
                    (__ubuf__ int32_t*) result[(r * t.k + row) * 256].GetPhyAddr(),
                    (__ubuf__ int32_t*) poly[r * t.k * t.k * 264].GetPhyAddr(),
                    (__ubuf__ int32_t*) rhat.GetPhyAddr(),
                    (__ubuf__ int32_t*) roots[512].GetPhyAddr(),
                    t.k,
                    row,
                    false);
                PipeBarrier<PIPE_ALL>();
            }
        }
    }
    __aicore__ inline void Erase() {
        using namespace AscendC;
        Duplicate(sb.Get<uint32_t>(), 0U, 3200);
        Duplicate(tb.Get<uint32_t>(), 0U, PQC_BATCH_TEMP_WORDS);
        Duplicate(ib.Get<uint32_t>(), 0U, 128);
        PipeBarrier<PIPE_ALL>();
    }
};
} // namespace ascend_pqc
#endif
