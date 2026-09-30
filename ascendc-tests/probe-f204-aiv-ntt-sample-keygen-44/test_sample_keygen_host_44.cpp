/**
 * @file test_sample_keygen_host_44.cpp
 * @brief C-DSA44-SAMPLE-KEYGEN Host（route=aiv-ntt · ML-DSA-44 ExpandS η=2 · (4,4)）。
 */

#include "f204_sample_keygen_44/expand_s_host.hpp"

#include "sha3.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

int g_fails = 0;

void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

void shake256_squeeze_at(void * /*ctx*/, const uint8_t seed[f204_sample_keygen_44::kCrhBytes],
                         uint16_t nonce, size_t offset, uint8_t *out, size_t outlen)
{
    sha3_ctx_t c;
    shake256_init(&c);
    shake_update(&c, seed, static_cast<size_t>(f204_sample_keygen_44::kCrhBytes));
    uint8_t t[2] = {static_cast<uint8_t>(nonce & 0xffu), static_cast<uint8_t>((nonce >> 8) & 0xffu)};
    shake_update(&c, t, 2);
    shake_xof(&c);
    std::vector<uint8_t> sink(offset + outlen);
    shake_out(&c, sink.data(), offset + outlen);
    std::memcpy(out, sink.data() + offset, outlen);
}

bool load_poly_line(const char *line, uint16_t expect_nonce, int32_t out[f204_sample_keygen_44::kN])
{
    unsigned nonce = 0;
    int n = 0;
    const char *p = line;
    if (std::sscanf(p, "%u%n", &nonce, &n) != 1) {
        return false;
    }
    if (nonce != expect_nonce) {
        return false;
    }
    p += n;
    for (int i = 0; i < f204_sample_keygen_44::kN; ++i) {
        int v = 0;
        if (std::sscanf(p, " %d%n", &v, &n) != 1) {
            return false;
        }
        out[i] = v;
        p += n;
    }
    return true;
}

void test_bounds_and_expand()
{
    uint8_t rhoprime[f204_sample_keygen_44::kCrhBytes];
    for (int i = 0; i < f204_sample_keygen_44::kCrhBytes; ++i) {
        rhoprime[i] = static_cast<uint8_t>((i * 17 + 3) & 0xFF);
    }

    int32_t s1[f204_sample_keygen_44::kL][f204_sample_keygen_44::kN];
    int32_t s2[f204_sample_keygen_44::kK][f204_sample_keygen_44::kN];
    f204_sample_keygen_44::expand_s1(s1, rhoprime, shake256_squeeze_at, nullptr);
    f204_sample_keygen_44::expand_s2(s2, rhoprime, shake256_squeeze_at, nullptr);

    for (int i = 0; i < f204_sample_keygen_44::kL; ++i) {
        expect(f204_sample_keygen_44::coeffs_in_eta(s1[i], f204_sample_keygen_44::kN,
                                                    f204_sample_keygen_44::kEta),
               "s1 bounds");
    }
    for (int i = 0; i < f204_sample_keygen_44::kK; ++i) {
        expect(f204_sample_keygen_44::coeffs_in_eta(s2[i], f204_sample_keygen_44::kN,
                                                    f204_sample_keygen_44::kEta),
               "s2 bounds");
    }
}

void test_vs_python_vectors(const char *path)
{
    FILE *f = std::fopen(path, "r");
    if (!f) {
        std::fprintf(stderr, "FAIL: open vectors %s\n", path);
        ++g_fails;
        return;
    }

    uint8_t rhoprime[f204_sample_keygen_44::kCrhBytes];
    char header[256];
    if (!std::fgets(header, sizeof(header), f)) {
        std::fprintf(stderr, "FAIL: empty vectors\n");
        ++g_fails;
        std::fclose(f);
        return;
    }
    if (std::strncmp(header, "SEED ", 5) != 0) {
        std::fprintf(stderr, "FAIL: bad seed header\n");
        ++g_fails;
        std::fclose(f);
        return;
    }
    const char *hex = header + 5;
    for (int i = 0; i < f204_sample_keygen_44::kCrhBytes; ++i) {
        unsigned v = 0;
        if (std::sscanf(hex + 2 * i, "%2x", &v) != 1) {
            std::fprintf(stderr, "FAIL: seed hex\n");
            ++g_fails;
            std::fclose(f);
            return;
        }
        rhoprime[i] = static_cast<uint8_t>(v);
    }

    char line[4096];
    for (uint16_t nonce = 0;
         nonce < static_cast<uint16_t>(f204_sample_keygen_44::kL + f204_sample_keygen_44::kK); ++nonce) {
        if (!std::fgets(line, sizeof(line), f)) {
            std::fprintf(stderr, "FAIL: missing poly nonce=%u\n", nonce);
            ++g_fails;
            break;
        }
        int32_t expect[f204_sample_keygen_44::kN];
        int32_t got[f204_sample_keygen_44::kN];
        if (!load_poly_line(line, nonce, expect)) {
            std::fprintf(stderr, "FAIL: parse poly nonce=%u\n", nonce);
            ++g_fails;
            break;
        }
        f204_sample_keygen_44::poly_uniform_eta2(got, rhoprime, nonce, shake256_squeeze_at, nullptr);
        for (int j = 0; j < f204_sample_keygen_44::kN; ++j) {
            if (got[j] != expect[j]) {
                std::fprintf(stderr, "FAIL: mismatch nonce=%u j=%d got=%d expect=%d\n", nonce, j, got[j],
                             expect[j]);
                ++g_fails;
                std::fclose(f);
                return;
            }
        }
    }
    std::fclose(f);
}

} // namespace

int main(int argc, char **argv)
{
    const char *vec = "vectors_expand_s_44.txt";
    if (argc >= 2) {
        vec = argv[1];
    }

    expect(f204_sample_keygen_44::kEta == 2, "eta");
    expect(f204_sample_keygen_44::kK == 4 && f204_sample_keygen_44::kL == 4, "k,l");
    test_bounds_and_expand();
    test_vs_python_vectors(vec);

    if (g_fails != 0) {
        std::fprintf(stderr, "probe-f204-aiv-ntt-sample-keygen-44: %d failure(s)\n", g_fails);
        return 1;
    }
    std::printf("probe-f204-aiv-ntt-sample-keygen-44: PASS (ExpandS η=2 (4,4) Host · aiv-ntt)\n");
    return 0;
}
