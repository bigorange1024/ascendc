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
constexpr int kN = 256;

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

} // namespace mldsa_arith
