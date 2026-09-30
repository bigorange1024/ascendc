/**
 * @file test_expand_mask_host_44.cpp
 * @brief C-DSA44-EXPAND-MASK Host vs Dilithium2 vendor poly_uniform_gamma1（ℓ=4 · γ₁=2¹⁷）。
 */
#include "f204_expand_mask_44/expand_mask_host.hpp"

extern "C" {
#include "sha3.h"
#include "params.h"
#include "poly.h"
}

#undef poly_uniform_gamma1

extern "C" {
void pqcrystals_ml_dsa_44_host_poly_uniform_gamma1(poly *a, const uint8_t seed[CRHBYTES],
                                                   uint16_t nonce);
}

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

int g_fails = 0;
static void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

static void shake256_squeeze_at(void *, const uint8_t seed[f204_expand_mask_44::kCrhBytes],
                                uint16_t nonce, size_t offset, uint8_t *out, size_t outlen)
{
    sha3_ctx_t c;
    shake256_init(&c);
    shake_update(&c, seed, f204_expand_mask_44::kCrhBytes);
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
    expect(f204_expand_mask_44::kGamma1 == GAMMA1, "GAMMA1");
    expect(f204_expand_mask_44::kGamma1 == (1 << 17), "gamma1=2^17");
    expect(f204_expand_mask_44::kL == 4 && L == 4, "L");
    expect(f204_expand_mask_44::kPolyzPackedBytes == 576, "POLYZ");
    expect(CRHBYTES == f204_expand_mask_44::kCrhBytes, "CRHBYTES");

    uint8_t seed[f204_expand_mask_44::kCrhBytes];
    for (int i = 0; i < f204_expand_mask_44::kCrhBytes; ++i) {
        seed[i] = static_cast<uint8_t>((i * 13 + 7) & 0xFF);
    }

    for (uint16_t nonce = 0; nonce < 20; ++nonce) {
        int32_t ours[f204_expand_mask_44::kN];
        poly vend{};
        f204_expand_mask_44::poly_uniform_gamma1(ours, seed, nonce, shake256_squeeze_at, nullptr);
        pqcrystals_ml_dsa_44_host_poly_uniform_gamma1(&vend, seed, nonce);
        expect(std::memcmp(ours, vend.coeffs, sizeof(ours)) == 0, "gamma1 vs vendor");
        expect(f204_expand_mask_44::coeffs_in_gamma1(ours, f204_expand_mask_44::kN), "bounds");
    }

    int32_t y[f204_expand_mask_44::kL][f204_expand_mask_44::kN];
    f204_expand_mask_44::expand_mask(y, seed, 0, shake256_squeeze_at, nullptr);
    f204_expand_mask_44::expand_mask(y, seed, 1, shake256_squeeze_at, nullptr);
    for (int i = 0; i < f204_expand_mask_44::kL; ++i) {
        expect(f204_expand_mask_44::coeffs_in_gamma1(y[i], f204_expand_mask_44::kN), "mask bounds");
    }

    if (g_fails) {
        std::fprintf(stderr, "probe-f204-aiv-ntt-expand-mask-44: %d FAIL\n", g_fails);
        return 1;
    }
    std::puts("probe-f204-aiv-ntt-expand-mask-44: PASS (γ₁=2¹⁷ · ℓ=4 · vs vendor)");
    return 0;
}
