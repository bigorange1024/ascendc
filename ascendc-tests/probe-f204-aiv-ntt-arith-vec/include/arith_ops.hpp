/**
 * @file arith_ops.hpp
 * @brief ML-DSA Z_q 算术：标量 Reduce32/Caddq/Montgomery；向量 Reduce32/Caddq。
 *
 * Reduce32 / Caddq 对齐 pqcrystals Dilithium / 设备 dsa_gm_*.hpp。
 * 向量版禁止 int64 Mul 冒充 montgomery 积（pointwise 另文件）。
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

} // namespace mldsa_arith
