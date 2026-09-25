#pragma once

/**
 * @file mod_q_host.hpp
 * @brief ML-DSA Z_q 标量算术（Host / CPU 孪生可引用；无 AscendC 依赖）。
 *
 * 对齐公开 Dilithium 参考：
 *   - montgomery_reduce：把 a 约到 ≈ a · 2^{-32} (mod q)
 *   - reduce32：有界输入上的「几乎中心」约简
 *   - caddq / freeze：落到 [0, q)
 *   - fqmul：Montgomery 域乘法
 *
 * 设备向量路径（AscendC LocalTensor）不在本头；见探针设计笔记。
 */

#include "f204_mod_q/mod_q_params.hpp"

#include <cstdint>

namespace f204_mod_q {

/**
 * Montgomery 约简。
 * 输入 a 满足 |a| < q·2^{31} 时，输出 r ≡ a·2^{-32} (mod q)，且 |r| < q。
 */
inline int32_t montgomery_reduce(int64_t a)
{
    const int32_t t = static_cast<int32_t>(static_cast<uint64_t>(a) * static_cast<uint32_t>(kQInv));
    const int64_t r = (a - static_cast<int64_t>(t) * static_cast<int64_t>(kDsaQ)) >> 32;
    return static_cast<int32_t>(r);
}

/**
 * reduce32：对有界 a（典型 a ≤ 2^{31}−2^{22}−1）计算 r ≡ a (mod q)，
 * 结果约在 [−(q−1)/2, (q−1)/2] 附近（实现不强制中心代表）。
 */
inline int32_t reduce32(int32_t a)
{
    const int32_t t = (a + kReduce32Bias) >> kReduce32Shift;
    return a - t * kDsaQ;
}

/** 若 a < 0 则加 q，否则不变（条件加，无分支语义可用掩码）。 */
inline int32_t caddq(int32_t a)
{
    a += (a >> 31) & kDsaQ;
    return a;
}

/** freeze：reduce32 后落到 [0, q)。 */
inline int32_t freeze(int32_t a)
{
    return caddq(reduce32(a));
}

/** 标准 floor-mod 到 [0, q)，用于 golden 对拍（允许任意 int64）。 */
inline int32_t mod_q_i64(int64_t x)
{
    int64_t r = x % static_cast<int64_t>(kDsaQ);
    if (r < 0) {
        r += kDsaQ;
    }
    return static_cast<int32_t>(r);
}

/** Montgomery 域乘法：返回 a·b·2^{-32} mod q（再 freeze 到 [0,q)）。 */
inline int32_t fqmul(int32_t a, int32_t b)
{
    return freeze(montgomery_reduce(static_cast<int64_t>(a) * static_cast<int64_t>(b)));
}

/** 模加到 [0, q)。 */
inline int32_t mod_add(int32_t a, int32_t b)
{
    return freeze(static_cast<int32_t>(static_cast<int64_t>(a) + static_cast<int64_t>(b)));
}

/** 模减到 [0, q)。 */
inline int32_t mod_sub(int32_t a, int32_t b)
{
    return freeze(static_cast<int32_t>(static_cast<int64_t>(a) - static_cast<int64_t>(b)));
}

} // namespace f204_mod_q
