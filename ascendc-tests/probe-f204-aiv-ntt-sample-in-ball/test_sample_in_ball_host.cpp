/**
 * @file test_sample_in_ball_host.cpp
 * @brief C-DSA-SAMPLE-IN-BALL Host vs vendor poly_challenge.
 */
#include "f204_sample_in_ball/sample_in_ball_host.hpp"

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

#undef poly_challenge
extern "C" {
void pqcrystals_ml_dsa_87_host_poly_challenge(poly *c, const uint8_t seed[CTILDEBYTES]);
}

int g_fails = 0;
static void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

static void shake256_squeeze_seed(void *, const uint8_t seed[f204_sample_in_ball::kCtildeBytes],
                                  size_t offset, uint8_t *out, size_t outlen)
{
    sha3_ctx_t c;
    shake256_init(&c);
    shake_update(&c, seed, f204_sample_in_ball::kCtildeBytes);
    shake_xof(&c);
    std::vector<uint8_t> sink(offset + outlen);
    shake_out(&c, sink.data(), offset + outlen);
    std::memcpy(out, sink.data() + offset, outlen);
}

int main()
{
    expect(TAU == f204_sample_in_ball::kTau, "TAU");
    expect(CTILDEBYTES == f204_sample_in_ball::kCtildeBytes, "CTILDEBYTES");

    for (int t = 0; t < 64; ++t) {
        uint8_t seed[f204_sample_in_ball::kCtildeBytes];
        for (int i = 0; i < f204_sample_in_ball::kCtildeBytes; ++i) {
            seed[i] = static_cast<uint8_t>((t * 31 + i * 7 + 11) & 0xFF);
        }
        int32_t ours[f204_sample_in_ball::kN];
        poly vend{};
        f204_sample_in_ball::sample_in_ball(ours, seed, shake256_squeeze_seed, nullptr);
        pqcrystals_ml_dsa_87_host_poly_challenge(&vend, seed);
        expect(std::memcmp(ours, vend.coeffs, sizeof(ours)) == 0, "challenge vs vendor");
        expect(f204_sample_in_ball::is_valid_challenge(ours, f204_sample_in_ball::kN,
                                                       f204_sample_in_ball::kTau),
               "tau / ±1");
    }

    if (g_fails) {
        std::fprintf(stderr, "test_sample_in_ball_host: %d FAIL\n", g_fails);
        return 1;
    }
    std::puts("test_sample_in_ball_host: PASS");
    return 0;
}
