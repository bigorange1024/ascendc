/**
 * @file test_expand_mask_host.cpp
 * @brief C-DSA-EXPAND-MASK Host vs vendor poly_uniform_gamma1.
 */
#include "f204_expand_mask/expand_mask_host.hpp"

extern "C" {
#include "sha3.h"
}

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

extern "C" {
#include "params.h"
#include "poly.h"
}

#undef poly_uniform_gamma1
extern "C" {
void pqcrystals_ml_dsa_87_host_poly_uniform_gamma1(poly *a, const uint8_t seed[CRHBYTES],
                                                   uint16_t nonce);
}

int g_fails = 0;
static void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

static void shake256_squeeze_at(void *, const uint8_t seed[f204_expand_mask::kCrhBytes],
                                uint16_t nonce, size_t offset, uint8_t *out, size_t outlen)
{
    sha3_ctx_t c;
    shake256_init(&c);
    shake_update(&c, seed, f204_expand_mask::kCrhBytes);
    uint8_t t[2] = {static_cast<uint8_t>(nonce & 0xffu),
                    static_cast<uint8_t>((nonce >> 8) & 0xffu)};
    shake_update(&c, t, 2);
    shake_xof(&c);
    std::vector<uint8_t> sink(offset + outlen);
    shake_out(&c, sink.data(), offset + outlen);
    std::memcpy(out, sink.data() + offset, outlen);
}

int main()
{
    expect(f204_expand_mask::kGamma1 == GAMMA1, "GAMMA1");
    expect(CRHBYTES == f204_expand_mask::kCrhBytes, "CRHBYTES");

    uint8_t seed[f204_expand_mask::kCrhBytes];
    for (int i = 0; i < f204_expand_mask::kCrhBytes; ++i) {
        seed[i] = static_cast<uint8_t>((i * 13 + 7) & 0xFF);
    }

    for (uint16_t nonce = 0; nonce < 20; ++nonce) {
        int32_t ours[f204_expand_mask::kN];
        poly vend{};
        f204_expand_mask::poly_uniform_gamma1(ours, seed, nonce, shake256_squeeze_at, nullptr);
        pqcrystals_ml_dsa_87_host_poly_uniform_gamma1(&vend, seed, nonce);
        expect(std::memcmp(ours, vend.coeffs, sizeof(ours)) == 0, "gamma1 vs vendor");
        expect(f204_expand_mask::coeffs_in_gamma1(ours, f204_expand_mask::kN), "bounds");
    }

    int32_t y[f204_expand_mask::kL][f204_expand_mask::kN];
    f204_expand_mask::expand_mask(y, seed, 0, shake256_squeeze_at, nullptr);
    f204_expand_mask::expand_mask(y, seed, 1, shake256_squeeze_at, nullptr);
    for (int i = 0; i < f204_expand_mask::kL; ++i) {
        expect(f204_expand_mask::coeffs_in_gamma1(y[i], f204_expand_mask::kN), "mask bounds");
    }

    if (g_fails) {
        std::fprintf(stderr, "test_expand_mask_host: %d FAIL\n", g_fails);
        return 1;
    }
    std::puts("test_expand_mask_host: PASS");
    return 0;
}
