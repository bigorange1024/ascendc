/**
 * @file arith_ops.hpp
 * @brief ML-DSA Z_q 算术：标量 Reduce32/Caddq/Montgomery；向量 Reduce32/Caddq；
 *        Pointwise V2-A = 2-limb schoolbook 向量 Mul + lane int64 mont。
 *
 * 硬约束：AscendC And/Xor/Or/Not 仅 int16/uint16 —— 禁止用 int32 按位拼 carry。
 * 禁止截断 Mul(int32) 冒充 64-bit 积。
 */
#pragma once

#include "kernel_operator.h"
#include "modular.hpp"

#include <cstdint>

namespace mldsa_arith {

constexpr int32_t kQ = 8380417;
constexpr int32_t kQinv = 58728449; // -q^{-1} mod 2^32
constexpr int32_t kGamma2 = (kQ - 1) / 32; // 261888 · γ₂=(q−1)/32
constexpr int32_t kAlpha = 2 * kGamma2;    // Decompose 步长
constexpr int32_t kDecomposeMid = (kQ - 1) / 2;
constexpr int kN = 256;
constexpr int kW1Packed = kN / 2; // PolyW1Pack 字节数

__aicore__ inline int32_t MontgomeryReduce(int64_t a)
{
    int32_t t = static_cast<int32_t>(static_cast<int64_t>(static_cast<int32_t>(a)) *
                                     static_cast<int64_t>(kQinv));
    t = static_cast<int32_t>((a - static_cast<int64_t>(t) * kQ) >> 32);
    return t;
}

__aicore__ inline int32_t Reduce32(int32_t a)
{
    int32_t t = (a + (1 << 22)) >> 23;
    return a - t * kQ;
}

__aicore__ inline int32_t Caddq(int32_t a)
{
    a += (a >> 31) & kQ;
    return a;
}

/** Dilithium Reduce32 向量：t=(a+2^22)>>23；a - t*q；q=2^23-8191。 */
__aicore__ inline void Reduce32Vec(AscendC::LocalTensor<int32_t> x,
                                   AscendC::LocalTensor<int32_t> scratch,
                                   AscendC::LocalTensor<int32_t> auxiliary, uint32_t count)
{
    AscendC::Adds(scratch, x, 1 << 22, count);
    AscendC::ShiftRight(scratch, scratch, 23, count);
    AscendC::ShiftLeft(auxiliary, scratch, 23, count);
    AscendC::Muls(scratch, scratch, 8191, count);
    AscendC::Sub(auxiliary, auxiliary, scratch, count);
    AscendC::Sub(x, x, auxiliary, count);
}

/** Dilithium Caddq ≡ single_ntt::AddModulusIfNegative(q)。 */
__aicore__ inline void CaddqVec(AscendC::LocalTensor<int32_t> x,
                                AscendC::LocalTensor<int32_t> scratch,
                                AscendC::LocalTensor<int32_t> auxiliary, uint32_t count)
{
    single_ntt::AddModulusIfNegative(x, scratch, auxiliary, kQ, count);
}

/**
 * V2-A hybrid：2-limb base 2^11 schoolbook（向量 Mul）→ lane 拼 int64 → Dilithium mont。
 * 不走 int32 And/Xor carry；不截断 Mul 冒充全积。
 * 临时：al/ah/bl/bh/ll/cross/hh/t0 各 ≥count。
 */
__aicore__ inline void PointwiseMontVecV2A(
    AscendC::LocalTensor<int32_t> out, AscendC::LocalTensor<int32_t> a,
    AscendC::LocalTensor<int32_t> b, AscendC::LocalTensor<int32_t> al,
    AscendC::LocalTensor<int32_t> ah, AscendC::LocalTensor<int32_t> bl,
    AscendC::LocalTensor<int32_t> bh, AscendC::LocalTensor<int32_t> ll,
    AscendC::LocalTensor<int32_t> cross, AscendC::LocalTensor<int32_t> hh,
    AscendC::LocalTensor<int32_t> t0, uint32_t count)
{
    constexpr int kLimbBits = 11;
    // al = a - (a>>11)<<11；ah = a>>11（禁 And 掩码）
    AscendC::ShiftRight(ah, a, kLimbBits, count);
    AscendC::ShiftLeft(t0, ah, kLimbBits, count);
    AscendC::Sub(al, a, t0, count);
    AscendC::ShiftRight(bh, b, kLimbBits, count);
    AscendC::ShiftLeft(t0, bh, kLimbBits, count);
    AscendC::Sub(bl, b, t0, count);

    AscendC::Mul(ll, al, bl, count);
    AscendC::Mul(t0, al, bh, count);
    AscendC::Mul(al, ah, bl, count); // reuse al as ah*bl scratch
    AscendC::Add(cross, t0, al, count);
    AscendC::Mul(hh, ah, bh, count);
    AscendC::PipeBarrier<PIPE_ALL>();

    for (uint32_t i = 0; i < count; ++i) {
        const int64_t p = static_cast<int64_t>(ll.GetValue(i)) +
                          (static_cast<int64_t>(cross.GetValue(i)) << kLimbBits) +
                          (static_cast<int64_t>(hh.GetValue(i)) << (2 * kLimbBits));
        out.SetValue(i, MontgomeryReduce(p));
    }
}

/** Dilithium Decompose（γ₂=(q−1)/32）：返回 a1，写 a0。禁 int32 And。 */
__aicore__ inline int32_t Decompose(int32_t *a0, int32_t a)
{
    int32_t a1 = (a + 127) >> 7;
    a1 = (a1 * 1025 + (1 << 21)) >> 22;
    a1 = a1 - ((a1 >> 4) << 4); // ≡ a1 & 15（a1≥0）
    *a0 = a - a1 * kAlpha;
    // *a0 -= (((q-1)/2 - *a0) >> 31) & q  →  t∈{0,−1}；*a0 += t*q
    int32_t t = (kDecomposeMid - *a0) >> 31;
    *a0 += t * kQ;
    return a1;
}

__aicore__ inline unsigned MakeHint(int32_t a0, int32_t a1)
{
    if (a0 > kGamma2 || a0 < -kGamma2 || (a0 == -kGamma2 && a1 != 0)) {
        return 1u;
    }
    return 0u;
}

__aicore__ inline int PolyChkNorm(const int32_t a[kN], int32_t B)
{
    if (B > (kQ - 1) / 8) {
        return 1;
    }
    for (int i = 0; i < kN; ++i) {
        int32_t t = a[i] >> 31;
        t = a[i] - (t & (2 * a[i])); // abs
        if (t >= B) {
            return 1;
        }
    }
    return 0;
}

__aicore__ inline void PolyW1Pack(uint8_t *r, const int32_t a[kN])
{
    for (int i = 0; i < kW1Packed; ++i) {
        // nibble：0..15 时 Add≡Or（禁 int32 Or）
        r[i] = static_cast<uint8_t>(a[2 * i] + (a[2 * i + 1] << 4));
    }
}

/**
 * Decompose 向量：a1→out，a0→a0Out。临时 scratch/auxiliary ≥count。
 * low4 用 Shift/Sub；中心化修正用算术右移 × q（禁 And）。
 */
__aicore__ inline void DecomposeVec(AscendC::LocalTensor<int32_t> a1Out,
                                    AscendC::LocalTensor<int32_t> a0Out,
                                    AscendC::LocalTensor<int32_t> a,
                                    AscendC::LocalTensor<int32_t> scratch,
                                    AscendC::LocalTensor<int32_t> auxiliary, uint32_t count)
{
    AscendC::Adds(scratch, a, 127, count);
    AscendC::ShiftRight(a1Out, scratch, 7, count);
    AscendC::Muls(scratch, a1Out, 1025, count);
    AscendC::Adds(scratch, scratch, 1 << 21, count);
    AscendC::ShiftRight(a1Out, scratch, 22, count);
    // a1 &= 15
    AscendC::ShiftRight(scratch, a1Out, 4, count);
    AscendC::ShiftLeft(scratch, scratch, 4, count);
    AscendC::Sub(a1Out, a1Out, scratch, count);
    AscendC::Muls(scratch, a1Out, kAlpha, count);
    AscendC::Sub(a0Out, a, scratch, count);
    // t = (mid - a0) >> 31；a0 += t * q
    AscendC::Duplicate(auxiliary, kDecomposeMid, count);
    AscendC::Sub(scratch, auxiliary, a0Out, count);
    AscendC::ShiftRight(scratch, scratch, 31, count);
    AscendC::Muls(scratch, scratch, kQ, count);
    AscendC::Add(a0Out, a0Out, scratch, count);
}

/** MakeHint：lane（条件密；向量 Compare+无 Or int32 收益差，作 A/B 对照）。 */
__aicore__ inline void MakeHintVec(AscendC::LocalTensor<int32_t> out,
                                   AscendC::LocalTensor<int32_t> a0,
                                   AscendC::LocalTensor<int32_t> a1, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        out.SetValue(i, static_cast<int32_t>(MakeHint(a0.GetValue(i), a1.GetValue(i))));
    }
}

/**
 * ChkNorm：|a| 用 Max(a,-a)（Abs 无 int32）+ lane 扫；out[0]=0/1，其余清 0。
 */
__aicore__ inline void ChkNormVec(AscendC::LocalTensor<int32_t> out,
                                  AscendC::LocalTensor<int32_t> a,
                                  AscendC::LocalTensor<int32_t> scratch, int32_t B,
                                  uint32_t count)
{
    AscendC::Muls(scratch, a, -1, count);
    AscendC::Max(scratch, a, scratch, count);
    AscendC::PipeBarrier<PIPE_ALL>();
    int hit = 0;
    if (B > (kQ - 1) / 8) {
        hit = 1;
    } else {
        for (uint32_t i = 0; i < count; ++i) {
            if (scratch.GetValue(i) >= B) {
                hit = 1;
                break;
            }
        }
    }
    AscendC::Duplicate(out, 0, count);
    out.SetValue(0, hit);
}

/**
 * PolyW1Pack 向量倾向：拆 even/odd（lane）+ ShiftLeft/Add（禁 Or）。
 * out[0..127] 为打包字节（存 int32 低 8 位）；out[128..] = 0。
 */
__aicore__ inline void PackW1Vec(AscendC::LocalTensor<int32_t> out,
                                 AscendC::LocalTensor<int32_t> a,
                                 AscendC::LocalTensor<int32_t> even,
                                 AscendC::LocalTensor<int32_t> odd, uint32_t /*count*/)
{
    for (int i = 0; i < kW1Packed; ++i) {
        even.SetValue(i, a.GetValue(2 * i));
        odd.SetValue(i, a.GetValue(2 * i + 1));
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::ShiftLeft(odd, odd, 4, kW1Packed);
    AscendC::Add(even, even, odd, kW1Packed);
    AscendC::Duplicate(out, 0, kN);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(out, even, kW1Packed);
}

} // namespace mldsa_arith
