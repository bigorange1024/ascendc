/**
 * @file slh_params.hpp
 * 950PR stack-pin: directory param=256f (forsBuf=11200 B ≤32KB)
 * @brief FIPS 205 SLH-DSA-SHAKE 六参数组（与同档 SHAKE 树参数相同；哈希实例不同）。
 *
 * 对照 liboqs `slh_shake.c` / `sig_slh_dsa.h`。
 */
#pragma once

#include <cstdint>

namespace slh_shake {

constexpr uint32_t kN = 32U; /* WOTS_PK / 跨槽批宽 = prm.n for this tree */
constexpr uint32_t kLgW = 4U;
constexpr uint32_t kW = 16U;
constexpr uint32_t kLen2 = 3U;
constexpr uint32_t kMaxN = 32U;
constexpr uint32_t kMaxLen = 67U; /* 2*32+3 */
constexpr uint32_t kMaxK = 35U;
constexpr uint32_t kMaxA = 9U;
constexpr uint32_t kMaxHp = 4U;
constexpr uint32_t kMaxM = 49U;
constexpr uint32_t kMaxMsg = 32U;
constexpr uint32_t kMaxPk = 64U;
constexpr uint32_t kMaxSk = 128U;
constexpr uint32_t kMaxSeedTriple = 96U; /* 3*32 */
constexpr uint32_t kMaxSig = 86016U; /* shake-256f + Sign AUTH_SHARD workspace */

enum class ParamId : uint32_t {
    Shake128s = 0,
    Shake128f = 1,
    Shake192s = 2,
    Shake192f = 3,
    Shake256s = 4,
    Shake256f = 5
};

enum class Mode : uint32_t { Keygen = 0, Wots = 1, Sign = 2, Verify = 3 };

struct Params {
    uint32_t n;
    uint32_t h;
    uint32_t d;
    uint32_t hp;
    uint32_t a;
    uint32_t k;
    uint32_t m;
};

__aicore__ inline uint32_t Len1(uint32_t n) { return (8U * n) / kLgW; }
__aicore__ inline uint32_t Len(uint32_t n) { return Len1(n) + kLen2; }

__aicore__ inline Params GetParams(ParamId id)
{
    Params p{};
    switch (id) {
    case ParamId::Shake128f:
        p.n = 16U;
        p.h = 66U;
        p.d = 22U;
        p.hp = 3U;
        p.a = 6U;
        p.k = 33U;
        p.m = 34U;
        break;
    case ParamId::Shake192s:
        p.n = 24U;
        p.h = 63U;
        p.d = 7U;
        p.hp = 9U;
        p.a = 14U;
        p.k = 17U;
        p.m = 39U;
        break;
    case ParamId::Shake192f:
        p.n = 24U;
        p.h = 66U;
        p.d = 22U;
        p.hp = 3U;
        p.a = 8U;
        p.k = 33U;
        p.m = 42U;
        break;
    case ParamId::Shake256s:
        p.n = 32U;
        p.h = 64U;
        p.d = 8U;
        p.hp = 8U;
        p.a = 14U;
        p.k = 22U;
        p.m = 47U;
        break;
    case ParamId::Shake256f:
        p.n = 32U;
        p.h = 68U;
        p.d = 17U;
        p.hp = 4U;
        p.a = 9U;
        p.k = 35U;
        p.m = 49U;
        break;
    default: /* 128s */
        p.n = 16U;
        p.h = 63U;
        p.d = 7U;
        p.hp = 9U;
        p.a = 12U;
        p.k = 14U;
        p.m = 30U;
        break;
    }
    return p;
}

/** σ = (1 + k(1+a) + h + d·len)·n */
__aicore__ inline uint32_t SigBytesFromParams(const Params &p)
{
    return (1U + p.k * (1U + p.a) + p.h + p.d * Len(p.n)) * p.n;
}

__aicore__ inline uint32_t PkBytes(const Params &p) { return 2U * p.n; }
__aicore__ inline uint32_t SkBytes(const Params &p) { return 4U * p.n; }
__aicore__ inline uint32_t SeedTriple(const Params &p) { return 3U * p.n; }

}  // namespace slh_shake
