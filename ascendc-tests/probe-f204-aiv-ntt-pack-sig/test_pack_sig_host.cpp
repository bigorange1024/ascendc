/**
 * @file test_pack_sig_host.cpp
 * @brief C-DSA-PACK-SIG Host vs pqcrystals ML-DSA-87 vendor pack.
 */
#include "f204_pack_sig/pack_host.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

extern "C" {
#include "params.h"
#include "poly.h"
#include "packing.h"
}

#undef polyz_pack
#undef polyz_unpack
#undef polyw1_pack
#undef pack_sig
#undef unpack_sig

extern "C" {
void pqcrystals_ml_dsa_87_host_polyz_pack(uint8_t *r, const poly *a);
void pqcrystals_ml_dsa_87_host_polyz_unpack(poly *r, const uint8_t *a);
void pqcrystals_ml_dsa_87_host_polyw1_pack(uint8_t *r, const poly *a);
void pqcrystals_ml_dsa_87_host_pack_sig(uint8_t sig[CRYPTO_BYTES], const uint8_t c[CTILDEBYTES],
                                        const polyvecl *z, const polyveck *h);
int pqcrystals_ml_dsa_87_host_unpack_sig(uint8_t c[CTILDEBYTES], polyvecl *z, polyveck *h,
                                         const uint8_t sig[CRYPTO_BYTES]);
}

int g_fails = 0;
static void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

static void fill_z_poly(int32_t a[f204_pack_sig::kN], std::mt19937_64 &rng)
{
    std::uniform_int_distribution<int32_t> d(-(f204_pack_sig::kGamma1 - 1), f204_pack_sig::kGamma1);
    for (int i = 0; i < f204_pack_sig::kN; ++i) {
        a[i] = d(rng);
    }
}

static void fill_w1_poly(int32_t a[f204_pack_sig::kN], std::mt19937_64 &rng)
{
    std::uniform_int_distribution<int> d(0, 15);
    for (int i = 0; i < f204_pack_sig::kN; ++i) {
        a[i] = d(rng);
    }
}

static void test_polyz_w1(std::mt19937_64 &rng)
{
    for (int t = 0; t < 200; ++t) {
        int32_t a[f204_pack_sig::kN];
        int32_t b[f204_pack_sig::kN];
        uint8_t buf[f204_pack_sig::kPolyzPackedBytes];
        uint8_t buf_v[f204_pack_sig::kPolyzPackedBytes];
        fill_z_poly(a, rng);
        f204_pack_sig::polyz_pack(buf, a);
        poly pa{};
        std::memcpy(pa.coeffs, a, sizeof(a));
        pqcrystals_ml_dsa_87_host_polyz_pack(buf_v, &pa);
        expect(std::memcmp(buf, buf_v, sizeof(buf)) == 0, "polyz_pack bytes vs vendor");
        f204_pack_sig::polyz_unpack(b, buf);
        expect(std::memcmp(a, b, sizeof(a)) == 0, "polyz roundtrip");

        fill_w1_poly(a, rng);
        uint8_t wbuf[f204_pack_sig::kPolyw1PackedBytes];
        uint8_t wbuf_v[f204_pack_sig::kPolyw1PackedBytes];
        f204_pack_sig::polyw1_pack(wbuf, a);
        std::memcpy(pa.coeffs, a, sizeof(a));
        pqcrystals_ml_dsa_87_host_polyw1_pack(wbuf_v, &pa);
        expect(std::memcmp(wbuf, wbuf_v, sizeof(wbuf)) == 0, "polyw1_pack vs vendor");
        if (g_fails) {
            return;
        }
    }
}

static void make_sparse_hint(int32_t h[f204_pack_sig::kK][f204_pack_sig::kN], std::mt19937_64 &rng)
{
    std::memset(h, 0, sizeof(int32_t) * f204_pack_sig::kK * f204_pack_sig::kN);
    std::uniform_int_distribution<int> pos(0, f204_pack_sig::kN - 1);
    // ≤ ω ones total, increasing indices per row for valid encoding
    int left = f204_pack_sig::kOmega;
    for (int i = 0; i < f204_pack_sig::kK && left > 0; ++i) {
        int n_i = std::min(left, 3 + static_cast<int>(rng() % 5));
        std::vector<int> idx;
        idx.reserve(static_cast<size_t>(n_i));
        while (static_cast<int>(idx.size()) < n_i) {
            int j = pos(rng);
            bool dup = false;
            for (int x : idx) {
                if (x == j) {
                    dup = true;
                    break;
                }
            }
            if (!dup) {
                idx.push_back(j);
            }
        }
        std::sort(idx.begin(), idx.end());
        for (int j : idx) {
            h[i][j] = 1;
        }
        left -= n_i;
    }
}

static void test_pack_sig(std::mt19937_64 &rng)
{
    for (int t = 0; t < 50; ++t) {
        uint8_t c[f204_pack_sig::kCtildeBytes];
        int32_t z[f204_pack_sig::kL][f204_pack_sig::kN];
        int32_t h[f204_pack_sig::kK][f204_pack_sig::kN];
        for (auto &b : c) {
            b = static_cast<uint8_t>(rng() & 0xFF);
        }
        for (int i = 0; i < f204_pack_sig::kL; ++i) {
            fill_z_poly(z[i], rng);
        }
        make_sparse_hint(h, rng);

        uint8_t sig[f204_pack_sig::kSigBytes];
        uint8_t sig_v[CRYPTO_BYTES];
        f204_pack_sig::pack_sig(sig, c, z, h);

        polyvecl zv{};
        polyveck hv{};
        for (int i = 0; i < L; ++i) {
            std::memcpy(zv.vec[i].coeffs, z[i], sizeof(z[i]));
        }
        for (int i = 0; i < K; ++i) {
            std::memcpy(hv.vec[i].coeffs, h[i], sizeof(h[i]));
        }
        pqcrystals_ml_dsa_87_host_pack_sig(sig_v, c, &zv, &hv);
        expect(CRYPTO_BYTES == f204_pack_sig::kSigBytes, "sig size");
        expect(std::memcmp(sig, sig_v, CRYPTO_BYTES) == 0, "pack_sig bytes vs vendor");

        uint8_t c2[f204_pack_sig::kCtildeBytes];
        int32_t z2[f204_pack_sig::kL][f204_pack_sig::kN];
        int32_t h2[f204_pack_sig::kK][f204_pack_sig::kN];
        expect(f204_pack_sig::unpack_sig(c2, z2, h2, sig), "unpack_sig ok");
        expect(std::memcmp(c, c2, sizeof(c)) == 0, "c roundtrip");
        expect(std::memcmp(z, z2, sizeof(z)) == 0, "z roundtrip");
        expect(std::memcmp(h, h2, sizeof(h)) == 0, "h roundtrip");
        if (g_fails) {
            return;
        }
    }
}

int main()
{
    expect(f204_pack_sig::kSigBytes == CRYPTO_BYTES, "CRYPTO_BYTES lock");
    expect(f204_pack_sig::kGamma1 == GAMMA1, "GAMMA1 lock");
    std::mt19937_64 rng(0xF2045119ULL);
    test_polyz_w1(rng);
    test_pack_sig(rng);
    if (g_fails) {
        std::fprintf(stderr, "test_pack_sig_host: %d FAIL\n", g_fails);
        return 1;
    }
    std::puts("test_pack_sig_host: PASS");
    return 0;
}
