/**
 * @file slh_params.hpp
 * @brief FIPS 205 SLH-DSA-SHAKE-128s/f 参数（实验算子用 · 非交付）。
 */
#pragma once

#include <cstdint>

namespace slh128 {

constexpr uint32_t kN = 16U;
constexpr uint32_t kLgW = 4U;
constexpr uint32_t kW = 16U;
constexpr uint32_t kLen1 = 32U;
constexpr uint32_t kLen2 = 3U;
constexpr uint32_t kLen = 35U;
constexpr uint32_t kPkBytes = 32U;
constexpr uint32_t kSkBytes = 64U;
constexpr uint32_t kSeedTriple = 48U;
constexpr uint32_t kMaxK = 33U;
constexpr uint32_t kMaxA = 12U;
constexpr uint32_t kMaxHp = 9U;
constexpr uint32_t kMaxM = 34U;
constexpr uint32_t kMaxMsg = 32U; // 实验固定消息长
constexpr uint32_t kSig128s = 7856U;
constexpr uint32_t kSig128f = 17088U;
constexpr uint32_t kMaxSig = kSig128f;

enum class ParamId : uint32_t { Shake128s = 0, Shake128f = 1 };
enum class Mode : uint32_t { Keygen = 0, Wots = 1, Sign = 2, Verify = 3 };

struct Params {
    uint32_t h;
    uint32_t d;
    uint32_t hp;
    uint32_t a;
    uint32_t k;
    uint32_t m;
};

__aicore__ inline Params GetParams(ParamId id)
{
    Params p{};
    if (id == ParamId::Shake128f) {
        p.h = 66U;
        p.d = 22U;
        p.hp = 3U;
        p.a = 6U;
        p.k = 33U;
        p.m = 34U;
    } else {
        p.h = 63U;
        p.d = 7U;
        p.hp = 9U;
        p.a = 12U;
        p.k = 14U;
        p.m = 30U;
    }
    return p;
}

__aicore__ inline uint32_t SigBytes(ParamId id)
{
    return (id == ParamId::Shake128f) ? kSig128f : kSig128s;
}

/** σ = (1 + k(1+a) + h + d·len)·n */
__aicore__ inline uint32_t SigBytesFromParams(const Params &p)
{
    return (1U + p.k * (1U + p.a) + p.h + p.d * kLen) * kN;
}

} // namespace slh128
