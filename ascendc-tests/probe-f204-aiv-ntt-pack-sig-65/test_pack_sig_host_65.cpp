/**
 * C-DSA65-PACK-SIG Host：σ=3309 · ĉ=48 · (k,ℓ)=(6,5) · ω=55 往返。
 */
#include "f204_pack_sig_65/pack_host.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
#include <algorithm>

namespace {
int g_fails = 0;
void expect(bool ok, const char *msg) {
  if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); ++g_fails; }
}
void fill_z(int32_t a[f204_pack_sig_65::kN], std::mt19937_64 &rng) {
  std::uniform_int_distribution<int32_t> d(-(f204_pack_sig_65::kGamma1 - 1), f204_pack_sig_65::kGamma1);
  for (int i = 0; i < f204_pack_sig_65::kN; ++i) a[i] = d(rng);
}
void fill_w1(int32_t a[f204_pack_sig_65::kN], std::mt19937_64 &rng) {
  std::uniform_int_distribution<int> d(0, 15);
  for (int i = 0; i < f204_pack_sig_65::kN; ++i) a[i] = d(rng);
}
void make_hint(int32_t h[f204_pack_sig_65::kK][f204_pack_sig_65::kN], std::mt19937_64 &rng) {
  std::memset(h, 0, sizeof(int32_t) * f204_pack_sig_65::kK * f204_pack_sig_65::kN);
  int left = f204_pack_sig_65::kOmega;
  for (int i = 0; i < f204_pack_sig_65::kK && left > 0; ++i) {
    int n_i = std::min(left, 2 + static_cast<int>(rng() % 4));
    std::vector<int> idx;
    while (static_cast<int>(idx.size()) < n_i) {
      int p = static_cast<int>(rng() % f204_pack_sig_65::kN);
      if (std::find(idx.begin(), idx.end(), p) == idx.end()) idx.push_back(p);
    }
    std::sort(idx.begin(), idx.end());
    for (int p : idx) h[i][p] = 1;
    left -= n_i;
  }
}
} // namespace

int main() {
  expect(f204_pack_sig_65::kSigBytes == 3309, "sig len");
  expect(f204_pack_sig_65::kK == 6 && f204_pack_sig_65::kL == 5, "k,l");
  expect(f204_pack_sig_65::kOmega == 55 && f204_pack_sig_65::kCtildeBytes == 48, "omega,c");
  std::mt19937_64 rng(20260930ULL);

  for (int t = 0; t < 300; ++t) {
    int32_t a[f204_pack_sig_65::kN], b[f204_pack_sig_65::kN];
    uint8_t buf[640];
    fill_z(a, rng);
    f204_pack_sig_65::polyz_pack(buf, a);
    f204_pack_sig_65::polyz_unpack(b, buf);
    expect(std::memcmp(a, b, sizeof(a)) == 0, "polyz rt");
    fill_w1(a, rng);
    uint8_t w[128];
    f204_pack_sig_65::polyw1_pack(w, a);
    for (int i = 0; i < f204_pack_sig_65::kN / 2; ++i) {
      expect((w[i] & 0x0F) == a[2 * i] && (w[i] >> 4) == a[2 * i + 1], "w1");
    }
    if (g_fails) break;
  }

  for (int t = 0; t < 40; ++t) {
    uint8_t c[48], c2[48];
    for (auto &x : c) x = static_cast<uint8_t>(rng() & 0xFF);
    int32_t z[5][256], z2[5][256], h[6][256], h2[6][256];
    for (int i = 0; i < 5; ++i) fill_z(z[i], rng);
    make_hint(h, rng);
    uint8_t sig[3309], sig2[3309];
    f204_pack_sig_65::pack_sig(sig, c, z, h);
    expect(f204_pack_sig_65::unpack_sig(c2, z2, h2, sig), "unpack");
    expect(std::memcmp(c, c2, 48) == 0, "c");
    expect(std::memcmp(z, z2, sizeof(z)) == 0, "z");
    expect(std::memcmp(h, h2, sizeof(h)) == 0, "h");
    f204_pack_sig_65::pack_sig(sig2, c2, z2, h2);
    expect(std::memcmp(sig, sig2, 3309) == 0, "sig bytes");
    if (g_fails) break;
  }

  if (g_fails) {
    std::fprintf(stderr, "probe-f204-aiv-ntt-pack-sig-65: %d fails\n", g_fails);
    return 1;
  }
  std::printf("probe-f204-aiv-ntt-pack-sig-65: PASS (σ=3309 Host · aiv-ntt)\n");
  return 0;
}
