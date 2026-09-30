/**
 * @file test_rounding_host_44.cpp
 * @brief C-DSA44-ROUNDING Host：f204_rounding_44 vs pqcrystals ML-DSA-44 vendor（γ₂=/88）。
 */
#include "f204_rounding_44/rounding_host.hpp"

#include <cstdint>
#include <cstdio>
#include <random>

extern "C" {
#include "params.h"
#include "rounding.h"
}

#undef power2round
#undef decompose
#undef make_hint
#undef use_hint

extern "C" {
int32_t pqcrystals_ml_dsa_44_host_power2round(int32_t *a0, int32_t a);
int32_t pqcrystals_ml_dsa_44_host_decompose(int32_t *a0, int32_t a);
unsigned int pqcrystals_ml_dsa_44_host_make_hint(int32_t a0, int32_t a1);
int32_t pqcrystals_ml_dsa_44_host_use_hint(int32_t a, unsigned int hint);
}

int g_fails = 0;

static void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

static void cross_vendor_grid()
{
    constexpr int32_t kQ = f204_rounding_44::kQ;
    constexpr int32_t g2 = f204_rounding_44::kGamma2;
    const int32_t samples[] = {
        0, 1, kQ - 1, g2, g2 + 1, kQ - g2, f204_rounding_44::kAlpha,
        f204_rounding_44::kAlpha - 1, (kQ - 1) / 2, (kQ - 1) / 2 + 1, 12345, 4000000};
    for (int32_t a : samples) {
        a = ((a % kQ) + kQ) % kQ;
        int32_t a0_o = 0, a0_v = 0;
        const int32_t a1_o = f204_rounding_44::decompose(&a0_o, a);
        const int32_t a1_v = pqcrystals_ml_dsa_44_host_decompose(&a0_v, a);
        expect(a1_o == a1_v && a0_o == a0_v, "decompose vs vendor");
        expect(f204_rounding_44::high_bits(a) == a1_o, "high_bits");
        expect(f204_rounding_44::low_bits(a) == a0_o, "low_bits");
        expect(f204_rounding_44::make_hint(a0_o, a1_o) ==
                   pqcrystals_ml_dsa_44_host_make_hint(a0_v, a1_v),
               "make_hint");
        expect(f204_rounding_44::use_hint(a, 0) == pqcrystals_ml_dsa_44_host_use_hint(a, 0),
               "use_hint0");
        expect(f204_rounding_44::use_hint(a, 1) == pqcrystals_ml_dsa_44_host_use_hint(a, 1),
               "use_hint1");

        int32_t p0_o = 0, p0_v = 0;
        const int32_t p1_o = f204_rounding_44::power2round(&p0_o, a);
        const int32_t p1_v = pqcrystals_ml_dsa_44_host_power2round(&p0_v, a);
        expect(p1_o == p1_v && p0_o == p0_v, "power2round");
        expect(a == (p1_o << f204_rounding_44::kD) + p0_o, "power2round recon");
    }
}

static void random_cross(std::mt19937_64 &rng)
{
    std::uniform_int_distribution<int32_t> dist(0, f204_rounding_44::kQ - 1);
    for (int i = 0; i < 20000; ++i) {
        const int32_t a = dist(rng);
        int32_t a0_o = 0, a0_v = 0;
        const int32_t a1_o = f204_rounding_44::decompose(&a0_o, a);
        const int32_t a1_v = pqcrystals_ml_dsa_44_host_decompose(&a0_v, a);
        if (a1_o != a1_v || a0_o != a0_v) {
            std::fprintf(stderr, "decompose mismatch a=%d ours=(%d,%d) vend=(%d,%d)\n", a, a1_o,
                         a0_o, a1_v, a0_v);
            ++g_fails;
            return;
        }
        if (f204_rounding_44::make_hint(a0_o, a1_o) !=
                pqcrystals_ml_dsa_44_host_make_hint(a0_v, a1_v) ||
            f204_rounding_44::use_hint(a, 0) != pqcrystals_ml_dsa_44_host_use_hint(a, 0) ||
            f204_rounding_44::use_hint(a, 1) != pqcrystals_ml_dsa_44_host_use_hint(a, 1)) {
            std::fprintf(stderr, "hint mismatch a=%d\n", a);
            ++g_fails;
            return;
        }
        int32_t p0_o = 0, p0_v = 0;
        if (f204_rounding_44::power2round(&p0_o, a) !=
                pqcrystals_ml_dsa_44_host_power2round(&p0_v, a) ||
            p0_o != p0_v) {
            std::fprintf(stderr, "power2round mismatch a=%d\n", a);
            ++g_fails;
            return;
        }
    }
}

int main()
{
    expect(f204_rounding_44::kGamma2 == GAMMA2, "GAMMA2 param lock");
    expect(f204_rounding_44::kGamma2 == 95232, "GAMMA2==95232");
    expect(f204_rounding_44::kQ == Q, "Q param lock");
    expect(GAMMA2 == (Q - 1) / 88, "vendor GAMMA2=/88");
    cross_vendor_grid();
    std::mt19937_64 rng(0xF2040044ULL);
    random_cross(rng);
    if (g_fails) {
        std::fprintf(stderr, "test_rounding_host_44: %d FAIL\n", g_fails);
        return 1;
    }
    std::puts("test_rounding_host_44: PASS");
    return 0;
}
