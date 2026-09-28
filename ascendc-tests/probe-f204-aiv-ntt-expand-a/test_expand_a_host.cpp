/**
 * @file test_expand_a_host.cpp
 * @brief C-DSA-EXPAND-A Host vs vendor poly_uniform.
 */
#include "f204_expand_a/expand_a_host.hpp"

extern "C" {
#include "sha3.h"
}

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

extern "C" {
#include "params.h"
#include "poly.h"
}

#undef poly_uniform
extern "C" {
void pqcrystals_ml_dsa_87_host_poly_uniform(poly *a, const uint8_t seed[SEEDBYTES], uint16_t nonce);
}

int g_fails = 0;
static void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

static void shake128_squeeze_at(void *, const uint8_t seed[f204_expand_a::kSeedBytes], uint16_t nonce,
                                size_t offset, uint8_t *out, size_t outlen)
{
    sha3_ctx_t c;
    shake128_init(&c);
    shake_update(&c, seed, f204_expand_a::kSeedBytes);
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
    expect(SEEDBYTES == f204_expand_a::kSeedBytes, "SEEDBYTES");
    expect(Q == f204_expand_a::kQ, "Q");

    uint8_t rho[f204_expand_a::kSeedBytes];
    for (int i = 0; i < f204_expand_a::kSeedBytes; ++i) {
        rho[i] = static_cast<uint8_t>((i * 19 + 5) & 0xFF);
    }

    for (int i = 0; i < f204_expand_a::kK; ++i) {
        for (int j = 0; j < f204_expand_a::kL; ++j) {
            uint16_t nonce = static_cast<uint16_t>((i << 8) + j);
            int32_t ours[f204_expand_a::kN];
            poly vend{};
            f204_expand_a::poly_uniform(ours, rho, nonce, shake128_squeeze_at, nullptr);
            pqcrystals_ml_dsa_87_host_poly_uniform(&vend, rho, nonce);
            expect(std::memcmp(ours, vend.coeffs, sizeof(ours)) == 0, "uniform vs vendor");
            expect(f204_expand_a::coeffs_in_q(ours, f204_expand_a::kN), "in Q");
        }
    }

    int32_t mat[f204_expand_a::kK][f204_expand_a::kL][f204_expand_a::kN];
    f204_expand_a::expand_a(mat, rho, shake128_squeeze_at, nullptr);
    expect(f204_expand_a::coeffs_in_q(mat[0][0], f204_expand_a::kN), "mat[0][0]");

    if (g_fails) {
        std::fprintf(stderr, "test_expand_a_host: %d FAIL\n", g_fails);
        return 1;
    }
    std::puts("test_expand_a_host: PASS");
    return 0;
}
