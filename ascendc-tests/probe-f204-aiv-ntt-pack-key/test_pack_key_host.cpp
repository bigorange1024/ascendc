/**
 * @file test_pack_key_host.cpp
 * @brief C-DSA-PACK-KEY Host（route=aiv-ntt）：η/t0/t1 与 pk/sk 往返。
 */
#include "f204_pack_key/pack_host.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

void test_poly_roundtrips(std::mt19937_64 &rng)
{
    std::uniform_int_distribution<int> eta_d(-f204_pack_key::kEta, f204_pack_key::kEta);
    std::uniform_int_distribution<int> t1_d(0, 0x3FF);
    const int half = 1 << (f204_pack_key::kD - 1);
    std::uniform_int_distribution<int> t0_d(-(half - 1), half);

    int32_t a[f204_pack_key::kN];
    int32_t b[f204_pack_key::kN];
    uint8_t buf[416];

    for (int trial = 0; trial < 500; ++trial) {
        for (int i = 0; i < f204_pack_key::kN; ++i) {
            a[i] = eta_d(rng);
        }
        f204_pack_key::polyeta_pack(buf, a);
        f204_pack_key::polyeta_unpack(b, buf);
        expect(std::memcmp(a, b, sizeof(a)) == 0, "polyeta roundtrip");

        for (int i = 0; i < f204_pack_key::kN; ++i) {
            a[i] = t1_d(rng);
        }
        f204_pack_key::polyt1_pack(buf, a);
        f204_pack_key::polyt1_unpack(b, buf);
        expect(std::memcmp(a, b, sizeof(a)) == 0, "polyt1 roundtrip");

        for (int i = 0; i < f204_pack_key::kN; ++i) {
            a[i] = t0_d(rng);
        }
        f204_pack_key::polyt0_pack(buf, a);
        f204_pack_key::polyt0_unpack(b, buf);
        expect(std::memcmp(a, b, sizeof(a)) == 0, "polyt0 roundtrip");
        if (g_fails) {
            return;
        }
    }
}

void test_pk_sk_roundtrip(std::mt19937_64 &rng)
{
    std::uniform_int_distribution<int> eta_d(-f204_pack_key::kEta, f204_pack_key::kEta);
    std::uniform_int_distribution<int> t1_d(0, 0x3FF);
    const int half = 1 << (f204_pack_key::kD - 1);
    std::uniform_int_distribution<int> t0_d(-(half - 1), half);
    std::uniform_int_distribution<int> byte_d(0, 255);

    uint8_t rho[f204_pack_key::kSeedBytes];
    uint8_t key[f204_pack_key::kSeedBytes];
    uint8_t tr[f204_pack_key::kTrBytes];
    int32_t s1[f204_pack_key::kL][f204_pack_key::kN];
    int32_t s2[f204_pack_key::kK][f204_pack_key::kN];
    int32_t t0[f204_pack_key::kK][f204_pack_key::kN];
    int32_t t1[f204_pack_key::kK][f204_pack_key::kN];

    for (int trial = 0; trial < 20; ++trial) {
        for (auto &x : rho) {
            x = static_cast<uint8_t>(byte_d(rng));
        }
        for (auto &x : key) {
            x = static_cast<uint8_t>(byte_d(rng));
        }
        for (auto &x : tr) {
            x = static_cast<uint8_t>(byte_d(rng));
        }
        for (int i = 0; i < f204_pack_key::kL; ++i) {
            for (int j = 0; j < f204_pack_key::kN; ++j) {
                s1[i][j] = eta_d(rng);
            }
        }
        for (int i = 0; i < f204_pack_key::kK; ++i) {
            for (int j = 0; j < f204_pack_key::kN; ++j) {
                s2[i][j] = eta_d(rng);
                t0[i][j] = t0_d(rng);
                t1[i][j] = t1_d(rng);
            }
        }

        uint8_t pk[f204_pack_key::kPublicKeyBytes];
        uint8_t sk[f204_pack_key::kSecretKeyBytes];
        f204_pack_key::pack_pk(pk, rho, t1);
        f204_pack_key::pack_sk(sk, rho, key, tr, s1, s2, t0);

        uint8_t rho2[f204_pack_key::kSeedBytes];
        int32_t t1b[f204_pack_key::kK][f204_pack_key::kN];
        f204_pack_key::unpack_pk(rho2, t1b, pk);
        expect(std::memcmp(rho, rho2, sizeof(rho)) == 0, "pk rho");
        expect(std::memcmp(t1, t1b, sizeof(t1)) == 0, "pk t1");

        uint8_t key2[f204_pack_key::kSeedBytes];
        uint8_t tr2[f204_pack_key::kTrBytes];
        int32_t s1b[f204_pack_key::kL][f204_pack_key::kN];
        int32_t s2b[f204_pack_key::kK][f204_pack_key::kN];
        int32_t t0b[f204_pack_key::kK][f204_pack_key::kN];
        f204_pack_key::unpack_sk(rho2, key2, tr2, s1b, s2b, t0b, sk);
        expect(std::memcmp(rho, rho2, sizeof(rho)) == 0, "sk rho");
        expect(std::memcmp(key, key2, sizeof(key)) == 0, "sk key");
        expect(std::memcmp(tr, tr2, sizeof(tr)) == 0, "sk tr");
        expect(std::memcmp(s1, s1b, sizeof(s1)) == 0, "sk s1");
        expect(std::memcmp(s2, s2b, sizeof(s2)) == 0, "sk s2");
        expect(std::memcmp(t0, t0b, sizeof(t0)) == 0, "sk t0");

        uint8_t pk2[f204_pack_key::kPublicKeyBytes];
        uint8_t sk2[f204_pack_key::kSecretKeyBytes];
        f204_pack_key::pack_pk(pk2, rho2, t1b);
        f204_pack_key::pack_sk(sk2, rho2, key2, tr2, s1b, s2b, t0b);
        expect(std::memcmp(pk, pk2, sizeof(pk)) == 0, "pk bytes");
        expect(std::memcmp(sk, sk2, sizeof(sk)) == 0, "sk bytes");
        if (g_fails) {
            return;
        }
    }
}

} // namespace

int main()
{
    expect(f204_pack_key::kPublicKeyBytes == 2592, "pk len");
    expect(f204_pack_key::kSecretKeyBytes == 4896, "sk len");
    std::mt19937_64 rng(20260925ULL);
    test_poly_roundtrips(rng);
    test_pk_sk_roundtrip(rng);
    if (g_fails) {
        std::fprintf(stderr, "probe-f204-aiv-ntt-pack-key: %d failure(s)\n", g_fails);
        return 1;
    }
    std::printf("probe-f204-aiv-ntt-pack-key: PASS (Host pack/unpack · aiv-ntt route)\n");
    return 0;
}
