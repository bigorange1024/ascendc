/**
 * @file params.hpp
 * @brief FIPS 205 SLH-DSA · KeyGen/Sign/Verify_internal 参数字节契约（Host）。
 *
 * 仅覆盖 internal 接口：NPU 无可用随机源，不提供外部 slh_keygen/slh_sign 的 RNG 语义。
 * 与 FIPS 205 Table 2、liboqs slh_*_internal 对齐。
 */
#pragma once

#include <cstdint>

namespace f205_slhdsa_internal {

enum class HashFamily : uint32_t { Shake = 0, Sha2 = 1 };

enum class ParamSet : uint32_t {
    P128s = 0,
    P128f = 1,
    P192s = 2,
    P192f = 3,
    P256s = 4,
    P256f = 5
};

struct Geom {
    uint32_t n;
    uint32_t pk;   /* 2n */
    uint32_t sk;   /* 4n */
    uint32_t seed; /* 3n = SK.seed||SK.prf||PK.seed */
    uint32_t sig;  /* 固定签名长 */
};

/** 设备侧当前仍把 internal 消息上限定为 32B；超过必须拒绝，禁止截断。 */
constexpr uint32_t kMaxInternalMsgBytes = 32U;

inline Geom GetGeom(ParamSet id)
{
    static const Geom g[] = {
        {16, 32, 64, 48, 7856},   // 128s
        {16, 32, 64, 48, 17088},  // 128f
        {24, 48, 96, 72, 16224},  // 192s
        {24, 48, 96, 72, 35664},  // 192f
        {32, 64, 128, 96, 29792}, // 256s
        {32, 64, 128, 96, 49856}, // 256f
    };
    const uint32_t i = static_cast<uint32_t>(id);
    return g[(i <= 5U) ? i : 0U];
}

inline const char *ParamName(ParamSet id)
{
    static const char *names[] = {"128s", "128f", "192s", "192f", "256s", "256f"};
    const uint32_t i = static_cast<uint32_t>(id);
    return (i <= 5U) ? names[i] : "?";
}

} // namespace f205_slhdsa_internal
