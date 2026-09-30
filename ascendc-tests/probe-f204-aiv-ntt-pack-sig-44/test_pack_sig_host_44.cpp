/**
 * C-DSA44-PACK-SIG Host：σ=2420 · ĉ=32 · (4,4) · ω=80 · γ₁=2¹⁷ · POLYW1=192。
 */
#include "f204_pack_sig_44/pack_host.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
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
void fill_z(int32_t a[f204_pack_sig_44::kN], std::mt19937_64 &rng)
{
    std::uniform_int_distribution<int32_t> d(-(f204_pack_sig_44::kGamma1 - 1),
                                             f204_pack_sig_44::kGamma1);
    for (int i = 0; i < f204_pack_sig_44::kN; ++i) {
        a[i] = d(rng);
    }
}
void fill_w1(int32_t a[f204_pack_sig_44::kN], std::mt19937_64 &rng)
{
    std::uniform_int_distribution<int> d(0, f204_pack_sig_44::kW1Max);
    for (int i = 0; i < f204_pack_sig_44::kN; ++i) {
        a[i] = d(rng);
    }
}
void make_hint(int32_t h[f204_pack_sig_44::kK][f204_pack_sig_44::kN], std::mt19937_64 &rng)
{
    std::memset(h, 0, sizeof(int32_t) * f204_pack_sig_44::kK * f204_pack_sig_44::kN);
    int left = f204_pack_sig_44::kOmega;
    for (int i = 0; i < f204_pack_sig_44::kK && left > 0; ++i) {
        int n_i = std::min(left, 3 + static_cast<int>(rng() % 8));
        std::vector<int> idx;
        while (static_cast<int>(idx.size()) < n_i) {
            int p = static_cast<int>(rng() % f204_pack_sig_44::kN);
            if (std::find(idx.begin(), idx.end(), p) == idx.end()) {
                idx.push_back(p);
            }
        }
        std::sort(idx.begin(), idx.end());
        for (int p : idx) {
            h[i][p] = 1;
        }
        left -= n_i;
    }
}
} // namespace

int main()
{
    expect(f204_pack_sig_44::kSigBytes == 2420, "sig len");
    expect(f204_pack_sig_44::kK == 4 && f204_pack_sig_44::kL == 4, "k,l");
    expect(f204_pack_sig_44::kOmega == 80 && f204_pack_sig_44::kCtildeBytes == 32, "omega,c");
    expect(f204_pack_sig_44::kPolyzPackedBytes == 576, "polyz");
    expect(f204_pack_sig_44::kPolyw1PackedBytes == 192, "polyw1");
    expect(f204_pack_sig_44::kGamma1 == (1 << 17), "gamma1");
    std::mt19937_64 rng(2026093044ULL);

    for (int t = 0; t < 300; ++t) {
        int32_t a[f204_pack_sig_44::kN], b[f204_pack_sig_44::kN];
        uint8_t buf[576];
        fill_z(a, rng);
        f204_pack_sig_44::polyz_pack(buf, a);
        f204_pack_sig_44::polyz_unpack(b, buf);
        expect(std::memcmp(a, b, sizeof(a)) == 0, "polyz rt");

        fill_w1(a, rng);
        uint8_t w[192];
        f204_pack_sig_44::polyw1_pack(w, a);
        for (int i = 0; i < f204_pack_sig_44::kN / 4; ++i) {
            int32_t c0 = w[3 * i + 0] & 0x3F;
            int32_t c1 = (w[3 * i + 0] >> 6) | ((w[3 * i + 1] & 0x0F) << 2);
            int32_t c2 = (w[3 * i + 1] >> 4) | ((w[3 * i + 2] & 0x03) << 4);
            int32_t c3 = w[3 * i + 2] >> 2;
            expect(c0 == a[4 * i + 0] && c1 == a[4 * i + 1] && c2 == a[4 * i + 2] &&
                       c3 == a[4 * i + 3],
                   "w1");
        }
        if (g_fails) {
            break;
        }
    }

    for (int t = 0; t < 40; ++t) {
        uint8_t c[32], c2[32];
        for (auto &x : c) {
            x = static_cast<uint8_t>(rng() & 0xFF);
        }
        int32_t z[4][256], z2[4][256], h[4][256], h2[4][256];
        for (int i = 0; i < 4; ++i) {
            fill_z(z[i], rng);
        }
        make_hint(h, rng);
        uint8_t sig[2420], sig2[2420];
        f204_pack_sig_44::pack_sig(sig, c, z, h);
        expect(f204_pack_sig_44::unpack_sig(c2, z2, h2, sig), "unpack");
        expect(std::memcmp(c, c2, 32) == 0, "c");
        expect(std::memcmp(z, z2, sizeof(z)) == 0, "z");
        expect(std::memcmp(h, h2, sizeof(h)) == 0, "h");
        f204_pack_sig_44::pack_sig(sig2, c2, z2, h2);
        expect(std::memcmp(sig, sig2, 2420) == 0, "sig bytes");
        if (g_fails) {
            break;
        }
    }

    if (g_fails) {
        std::fprintf(stderr, "probe-f204-aiv-ntt-pack-sig-44: %d fails\n", g_fails);
        return 1;
    }
    std::printf("probe-f204-aiv-ntt-pack-sig-44: PASS (σ=2420 Host · aiv-ntt)\n");
    return 0;
}
