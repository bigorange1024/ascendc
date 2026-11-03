/**
 * ML-DSA 批处理设备/Host 组件（950）。
 * 隶属跨请求 batch 吞吐路线；勿与 910 aiv-ntt-shard 混读。
 */
#ifndef ASCEND_PQC_MLDSA_CUBE_TABLES_HPP
#define ASCEND_PQC_MLDSA_CUBE_TABLES_HPP

#include <array>
#include <cstdint>
#include <vector>

namespace ascend_pqc::cube {
constexpr int kQ = 8380417;
constexpr int kN = 256;
constexpr int kDigits = 3;
constexpr int kMatrixBytes = kDigits * kDigits * kN * kN;

inline int32_t Canonical(int64_t x) {
    x %= kQ;
    return static_cast<int32_t>(x < 0 ? x + kQ : x);
}

inline int32_t Pow(int32_t a, int exponent) {
    int32_t out = 1;
    for (; exponent; exponent >>= 1, a = Canonical(int64_t(a) * a))
        if (exponent & 1)
            out = Canonical(int64_t(out) * a);
    return out;
}

inline std::array<int32_t, kN> Roots() {
    std::array<int32_t, kN> roots{};
    for (unsigned i = 1; i < kN; ++i) {
        unsigned reverse = 0;
        for (unsigned bit = 0; bit < 8; ++bit)
            reverse = (reverse << 1) | ((i >> bit) & 1);
        roots[i] = Pow(1753, static_cast<int>(reverse));
    }
    return roots;
}

// Ordinary canonical residues, including inverse normalization by 1/256.
// There is no Montgomery factor at the production KeyGen stage boundary.
inline void Transform(std::array<int32_t, kN>& a, bool inverse) {
    const auto roots = Roots();
    int index = inverse ? 255 : 1;
    for (int len = inverse ? 1 : 128; inverse ? len <= 128 : len >= 1;
         len = inverse ? len * 2 : len / 2) {
        for (int start = 0; start < kN; start += 2 * len) {
            const int32_t root = inverse ? kQ - roots[index--] : roots[index++];
            for (int j = start; j < start + len; ++j) {
                const int32_t x = a[j], y = a[j + len];
                if (inverse) {
                    a[j] = Canonical(int64_t(x) + y);
                    a[j + len] = Canonical(int64_t(x - y) * root);
                } else {
                    const int32_t term = Canonical(int64_t(y) * root);
                    a[j] = Canonical(int64_t(x) + term);
                    a[j + len] = Canonical(int64_t(x) - term);
                }
            }
        }
    }
    if (inverse)
        for (auto& x : a)
            x = Canonical(int64_t(x) * 8347681);
}

// ND [input coefficient, output coefficient], then nine signed INT8 BAT
// planes [output digit, input digit]. Constant construction is outside timing.
inline std::vector<int8_t> BuildMatrix(bool inverse) {
    std::vector<int8_t> packed(kMatrixBytes);
    for (int input = 0; input < kN; ++input) {
        std::array<int32_t, kN> basis{};
        basis[input] = 1;
        Transform(basis, inverse);
        for (int output = 0; output < kN; ++output) {
            int weight = 1;
            for (int inDigit = 0; inDigit < kDigits; ++inDigit) {
                int value = Canonical(int64_t(basis[output]) * weight);
                if (value > kQ / 2)
                    value -= kQ;
                for (int outDigit = 0; outDigit < kDigits; ++outDigit) {
                    // Use nonnegative remainder: C++ % on negative values
                    // would not produce the balanced signed base-256 digit.
                    int digit = ((value + 128) % 256 + 256) % 256 - 128;
                    if (outDigit == kDigits - 1)
                        digit = value;
                    packed[(outDigit * kDigits + inDigit) * kN * kN + input * kN + output] =
                        static_cast<int8_t>(digit);
                    value = (value - digit) / 256;
                }
                weight = Canonical(int64_t(weight) * 256);
            }
        }
    }
    return packed;
}
} // namespace ascend_pqc::cube
#endif
