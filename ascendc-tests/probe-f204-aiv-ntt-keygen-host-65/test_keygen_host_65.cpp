/**
 * @file test_keygen_host_65.cpp
 * @brief C-DSA65-KEYGEN Host（route=aiv-ntt）：ACVP ML-DSA-65 KeyGen + PACK-65 交叉。
 */
#include "f204_pack_key_65/pack_host.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

extern "C" int pqcrystals_ml_dsa_65_host_keypair_from_seed(uint8_t *pk, uint8_t *sk,
                                                           const uint8_t seed[32]);

namespace {

constexpr int kPk = f204_pack_key_65::kPublicKeyBytes;   // 1952
constexpr int kSk = f204_pack_key_65::kSecretKeyBytes;   // 4032
constexpr int kK = f204_pack_key_65::kK;
constexpr int kL = f204_pack_key_65::kL;
constexpr int kN = f204_pack_key_65::kN;

int g_fails = 0;

void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

std::vector<uint8_t> hex_to_bytes(const std::string &hex)
{
    std::vector<uint8_t> out;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        unsigned v = 0;
        if (std::sscanf(hex.c_str() + i, "%2x", &v) != 1) {
            return {};
        }
        out.push_back(static_cast<uint8_t>(v));
    }
    return out;
}

struct Vec {
    std::vector<uint8_t> seed, pk, sk;
};

std::vector<Vec> load_acvp_mldsa65(const char *path)
{
    std::ifstream in(path);
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::vector<Vec> out;
    const std::string marker = "\"parameterSet\": \"ML-DSA-65\"";
    size_t pos = content.find(marker);
    if (pos == std::string::npos) {
        return out;
    }
    size_t end = content.find("\"parameterSet\":", pos + marker.size());
    if (end == std::string::npos) {
        end = content.size();
    }
    std::string section = content.substr(pos, end - pos);

    auto next_field = [&](size_t &p, const char *key) -> std::string {
        std::string k = std::string("\"") + key + "\": \"";
        size_t a = section.find(k, p);
        if (a == std::string::npos) {
            return {};
        }
        a += k.size();
        size_t b = section.find('"', a);
        if (b == std::string::npos) {
            return {};
        }
        p = b + 1;
        return section.substr(a, b - a);
    };

    size_t p = 0;
    while (true) {
        std::string seed = next_field(p, "seed");
        if (seed.empty()) {
            break;
        }
        std::string pk = next_field(p, "pk");
        std::string sk = next_field(p, "sk");
        if (pk.empty() || sk.empty()) {
            break;
        }
        Vec v;
        v.seed = hex_to_bytes(seed);
        v.pk = hex_to_bytes(pk);
        v.sk = hex_to_bytes(sk);
        if (v.seed.size() == 32 && v.pk.size() == static_cast<size_t>(kPk) &&
            v.sk.size() == static_cast<size_t>(kSk)) {
            out.push_back(std::move(v));
        }
    }
    return out;
}

void test_pack_cross(const uint8_t *pk, const uint8_t *sk)
{
    uint8_t rho[32], key[32], tr[64];
    int32_t s1[kL][kN], s2[kK][kN], t0[kK][kN], t1[kK][kN];
    f204_pack_key_65::unpack_pk(rho, t1, pk);
    f204_pack_key_65::unpack_sk(rho, key, tr, s1, s2, t0, sk);
    uint8_t pk2[kPk], sk2[kSk];
    f204_pack_key_65::pack_pk(pk2, rho, t1);
    f204_pack_key_65::pack_sk(sk2, rho, key, tr, s1, s2, t0);
    expect(std::memcmp(pk, pk2, kPk) == 0, "pack cross pk");
    expect(std::memcmp(sk, sk2, kSk) == 0, "pack cross sk");
}

} // namespace

int main(int argc, char **argv)
{
    expect(kPk == 1952 && kSk == 4032, "pk/sk sizes");
    expect(kK == 6 && kL == 5, "k,l");

    const char *acvp = argc >= 2 ? argv[1] : nullptr;
    if (!acvp) {
        std::fprintf(stderr, "FAIL: need ACVP path\n");
        return 2;
    }
    auto vecs = load_acvp_mldsa65(acvp);
    expect(!vecs.empty(), "load ACVP ML-DSA-65 vectors");
    std::printf("ACVP ML-DSA-65 vectors: %zu\n", vecs.size());

    for (size_t i = 0; i < vecs.size(); ++i) {
        uint8_t pk[kPk], sk[kSk];
        pqcrystals_ml_dsa_65_host_keypair_from_seed(pk, sk, vecs[i].seed.data());
        if (std::memcmp(pk, vecs[i].pk.data(), kPk) != 0) {
            std::fprintf(stderr, "FAIL: pk mismatch tc=%zu\n", i);
            ++g_fails;
            break;
        }
        if (std::memcmp(sk, vecs[i].sk.data(), kSk) != 0) {
            std::fprintf(stderr, "FAIL: sk mismatch tc=%zu\n", i);
            ++g_fails;
            break;
        }
        test_pack_cross(pk, sk);
        if (g_fails) {
            break;
        }
    }

    if (g_fails) {
        std::fprintf(stderr, "probe-f204-aiv-ntt-keygen-host-65: %d failure(s)\n", g_fails);
        return 1;
    }
    std::printf("probe-f204-aiv-ntt-keygen-host-65: PASS (%zu ACVP · pack cross · aiv-ntt Host)\n",
                vecs.size());
    return 0;
}
