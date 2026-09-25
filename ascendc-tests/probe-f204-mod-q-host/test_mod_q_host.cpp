/**
 * @file test_mod_q_host.cpp
 * @brief C-DSA-MOD-Q host 探针：校验 f204_mod_q 与 int64 floor-mod / Montgomery 语义。
 *
 * 编译（无 CANN）：
 *   g++ -std=c++17 -O2 -I../../library/shared -o test_mod_q_host test_mod_q_host.cpp
 * 或：bash run.sh
 */

#include "f204_mod_q/mod_q_host.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>

namespace {

int g_fails = 0;

void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

/** freeze(a) ∈ [0,q) 且 ≡ a (mod q)。输入取 Dilithium reduce32 声称上界内。 */
void test_freeze_range(std::mt19937_64 &rng, int n)
{
    const int64_t amax = (1LL << 31) - (1LL << 22) - 1;
    std::uniform_int_distribution<int64_t> dist(-amax, amax);
    for (int i = 0; i < n; ++i) {
        const int32_t a = static_cast<int32_t>(dist(rng));
        const int32_t r = f204_mod_q::freeze(a);
        const int32_t g = f204_mod_q::mod_q_i64(static_cast<int64_t>(a));
        if (r != g || r < 0 || r >= f204_mod_q::kDsaQ) {
            std::fprintf(stderr, "freeze mismatch a=%d r=%d g=%d\n", a, r, g);
            ++g_fails;
            return;
        }
    }
}

/**
 * montgomery_reduce(a) ≡ a · 2^{-32} (mod q)。
 * 用 golden：freeze(mont(a)) == mod_q_i64(a * inv(2^32) mod q)。
 */
/** 2^{32}^{-1} mod q（Fermat）。 */
int64_t r_inv_mod_q()
{
    const int64_t base = (1LL << 32) % f204_mod_q::kDsaQ;
    int64_t exp = f204_mod_q::kDsaQ - 2;
    int64_t res = 1;
    int64_t b = base;
    while (exp > 0) {
        if (exp & 1) {
            res = (res * b) % f204_mod_q::kDsaQ;
        }
        b = (b * b) % f204_mod_q::kDsaQ;
        exp >>= 1;
    }
    return res;
}

void test_montgomery(std::mt19937_64 &rng, int n)
{
    const int64_t Rinv = r_inv_mod_q();
    std::uniform_int_distribution<int64_t> dist(-(1LL << 40), (1LL << 40));
    for (int i = 0; i < n; ++i) {
        // 收紧到 |a| < q·2^{31} 的安全区（用 2^40 足够小）
        const int64_t a = dist(rng);
        const int32_t r = f204_mod_q::freeze(f204_mod_q::montgomery_reduce(a));
        // 分步取模，避免 a·Rinv 在扩域前溢出直觉；此处 |a|<2^40、Rinv<q 乘积 < 2^63
        const int32_t g2 =
            f204_mod_q::mod_q_i64(static_cast<int64_t>(f204_mod_q::mod_q_i64(a)) * Rinv);
        if (r != g2) {
            std::fprintf(stderr, "mont mismatch a=%lld r=%d g2=%d\n", static_cast<long long>(a), r, g2);
            ++g_fails;
            return;
        }
    }
}

void test_fqmul(std::mt19937_64 &rng, int n)
{
    const int64_t Rinv = r_inv_mod_q();
    std::uniform_int_distribution<int32_t> dist(0, f204_mod_q::kDsaQ - 1);
    for (int i = 0; i < n; ++i) {
        const int32_t a = dist(rng);
        const int32_t b = dist(rng);
        const int32_t r = f204_mod_q::fqmul(a, b);
        // 禁止 (a*b*Rinv) 一次乘满 int64 溢出：先 (a*b mod q)*Rinv
        const int32_t ab = f204_mod_q::mod_q_i64(static_cast<int64_t>(a) * static_cast<int64_t>(b));
        const int32_t g = f204_mod_q::mod_q_i64(static_cast<int64_t>(ab) * Rinv);
        if (r != g) {
            std::fprintf(stderr, "fqmul mismatch a=%d b=%d r=%d g=%d\n", a, b, r, g);
            ++g_fails;
            return;
        }
    }
}

void test_add_sub(std::mt19937_64 &rng, int n)
{
    std::uniform_int_distribution<int32_t> dist(0, f204_mod_q::kDsaQ - 1);
    for (int i = 0; i < n; ++i) {
        const int32_t a = dist(rng);
        const int32_t b = dist(rng);
        const int32_t s = f204_mod_q::mod_add(a, b);
        const int32_t d = f204_mod_q::mod_sub(a, b);
        expect(s == f204_mod_q::mod_q_i64(static_cast<int64_t>(a) + b), "mod_add");
        expect(d == f204_mod_q::mod_q_i64(static_cast<int64_t>(a) - b), "mod_sub");
        if (g_fails) {
            return;
        }
    }
}

void test_constants()
{
    expect(f204_mod_q::kDsaQ == 8380417, "q");
    expect(f204_mod_q::kQInv == 58728449, "QINV");
    // q * QINV ≡ 1 (mod 2^32)
    const uint64_t prod =
        static_cast<uint64_t>(static_cast<uint32_t>(f204_mod_q::kDsaQ)) *
        static_cast<uint32_t>(f204_mod_q::kQInv);
    expect((prod & 0xffffffffULL) == 1ULL, "q*QINV mod 2^32 == 1");
    expect(f204_mod_q::kBarrettMu46 == 8396807, "Barrett μ46");
}

} // namespace

int main()
{
    std::mt19937_64 rng(20260925ULL);
    test_constants();
    test_freeze_range(rng, 200000);
    test_montgomery(rng, 100000);
    test_fqmul(rng, 100000);
    test_add_sub(rng, 100000);

    if (g_fails != 0) {
        std::fprintf(stderr, "probe-f204-mod-q-host: %d failure(s)\n", g_fails);
        return 1;
    }
    std::printf("probe-f204-mod-q-host: PASS (q=%d, freeze/mont/fqmul/add/sub)\n", f204_mod_q::kDsaQ);
    return 0;
}
