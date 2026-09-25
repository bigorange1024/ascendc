/**
 * @file test_keygen_host.cpp
 * @brief C-DSA87-KEYGEN Host（route=aiv-ntt）：ACVP ML-DSA-87 KeyGen 对拍 + PACK 交叉。
 */
#include "f204_pack_key/pack_host.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

extern "C" int pqcrystals_ml_dsa_87_host_keypair_from_seed(uint8_t *pk, uint8_t *sk,
                                                           const uint8_t seed[32]);

namespace {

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

/** 极简抽取：读 ACVP JSON 中 ML-DSA-87 的 seed/pk/sk 行（不引第三方 JSON 库）。 */
struct Vec {
    std::vector<uint8_t> seed, pk, sk;
};

std::vector<Vec> load_acvp_mldsa87(const char *path)
{
    std::ifstream in(path);
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::vector<Vec> out;
    // 定位 parameterSet ML-DSA-87 段
    const std::string marker = "\"parameterSet\": \"ML-DSA-87\"";
    size_t pos = content.find(marker);
    if (pos == std::string::npos) {
        return out;
    }
    // 直到下一个 parameterSet 或文件结束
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
        if (v.seed.size() == 32 && v.pk.size() == 2592 && v.sk.size() == 4896) {
            out.push_back(std::move(v));
        }
    }
    return out;
}

void test_pack_cross(const uint8_t *pk, const uint8_t *sk)
{
    uint8_t rho[32], key[32], tr[64];
    int32_t s1[7][256], s2[8][256], t0[8][256], t1[8][256];
    f204_pack_key::unpack_pk(rho, t1, pk);
    f204_pack_key::unpack_sk(rho, key, tr, s1, s2, t0, sk);
    uint8_t pk2[2592], sk2[4896];
    f204_pack_key::pack_pk(pk2, rho, t1);
    f204_pack_key::pack_sk(sk2, rho, key, tr, s1, s2, t0);
    expect(std::memcmp(pk, pk2, 2592) == 0, "pack cross pk");
    expect(std::memcmp(sk, sk2, 4896) == 0, "pack cross sk");
}

} // namespace

int main(int argc, char **argv)
{
    const char *acvp = argc >= 2
                           ? argv[1]
                           : "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-keyGen-FIPS204/internalProjection.json";
    // 相对 REPO：run.sh 会传绝对路径
    auto vecs = load_acvp_mldsa87(acvp);
    expect(!vecs.empty(), "load ACVP ML-DSA-87 vectors");
    std::printf("ACVP ML-DSA-87 vectors: %zu\n", vecs.size());

    for (size_t i = 0; i < vecs.size(); ++i) {
        uint8_t pk[2592], sk[4896];
        pqcrystals_ml_dsa_87_host_keypair_from_seed(pk, sk, vecs[i].seed.data());
        if (std::memcmp(pk, vecs[i].pk.data(), 2592) != 0) {
            std::fprintf(stderr, "FAIL: pk mismatch tc=%zu\n", i);
            ++g_fails;
            break;
        }
        if (std::memcmp(sk, vecs[i].sk.data(), 4896) != 0) {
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
        std::fprintf(stderr, "probe-f204-aiv-ntt-keygen-host: %d failure(s)\n", g_fails);
        return 1;
    }
    std::printf("probe-f204-aiv-ntt-keygen-host: PASS (%zu ACVP · pack cross · aiv-ntt route Host)\n",
                vecs.size());
    return 0;
}
