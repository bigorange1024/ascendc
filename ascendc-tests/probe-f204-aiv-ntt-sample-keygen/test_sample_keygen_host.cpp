/**
 * @file test_sample_keygen_host.cpp
 * @brief C-DSA-SAMPLE-KEYGEN Host 探针（route=aiv-ntt · ML-DSA-87 ExpandS η=2）。
 *
 * 与 golden_sample_keygen.py 同种子对拍；SHAKE256 编译期链接 tiny_sha3（非运行时 thirdparty 动态库）。
 *
 * 编译：bash run.sh
 */

#include "f204_sample_keygen/expand_s_host.hpp"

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

/** tiny_sha3：按 offset 续挤 SHAKE256(seed‖nonce) 的 [offset, offset+outlen)。 */
void shake256_squeeze_at(void * /*ctx*/, const uint8_t seed[f204_sample_keygen::kCrhBytes],
                         uint16_t nonce, size_t offset, uint8_t *out, size_t outlen)
{
    sha3_ctx_t c;
    shake256_init(&c);
    shake_update(&c, seed, static_cast<size_t>(f204_sample_keygen::kCrhBytes));
    uint8_t t[2] = {static_cast<uint8_t>(nonce & 0xffu), static_cast<uint8_t>((nonce >> 8) & 0xffu)};
    shake_update(&c, t, 2);
    shake_xof(&c);
    // 丢弃前 offset 字节，再取 outlen
    std::vector<uint8_t> sink(offset + outlen);
    shake_out(&c, sink.data(), offset + outlen);
    std::memcpy(out, sink.data() + offset, outlen);
}

/** 解析 Python 导出的一行：nonce 后跟 256 个十进制系数。 */
bool load_poly_line(const char *line, uint16_t expect_nonce, int32_t out[f204_sample_keygen::kN])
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
    for (int i = 0; i < f204_sample_keygen::kN; ++i) {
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
    uint8_t rhoprime[f204_sample_keygen::kCrhBytes];
    for (int i = 0; i < f204_sample_keygen::kCrhBytes; ++i) {
        rhoprime[i] = static_cast<uint8_t>((i * 17 + 3) & 0xFF);
    }

    int32_t s1[f204_sample_keygen::kL][f204_sample_keygen::kN];
    int32_t s2[f204_sample_keygen::kK][f204_sample_keygen::kN];
    f204_sample_keygen::expand_s1(s1, rhoprime, shake256_squeeze_at, nullptr);
    f204_sample_keygen::expand_s2(s2, rhoprime, shake256_squeeze_at, nullptr);

    for (int i = 0; i < f204_sample_keygen::kL; ++i) {
        expect(f204_sample_keygen::coeffs_in_eta(s1[i], f204_sample_keygen::kN, f204_sample_keygen::kEta),
               "s1 bounds");
    }
    for (int i = 0; i < f204_sample_keygen::kK; ++i) {
        expect(f204_sample_keygen::coeffs_in_eta(s2[i], f204_sample_keygen::kN, f204_sample_keygen::kEta),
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

    uint8_t rhoprime[f204_sample_keygen::kCrhBytes];
    char header[256];
    if (!std::fgets(header, sizeof(header), f)) {
        std::fprintf(stderr, "FAIL: empty vectors\n");
        ++g_fails;
        std::fclose(f);
        return;
    }
    // 行格式：SEED_HEX
    if (std::strncmp(header, "SEED ", 5) != 0) {
        std::fprintf(stderr, "FAIL: bad seed header\n");
        ++g_fails;
        std::fclose(f);
        return;
    }
    const char *hex = header + 5;
    for (int i = 0; i < f204_sample_keygen::kCrhBytes; ++i) {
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
    for (uint16_t nonce = 0; nonce < static_cast<uint16_t>(f204_sample_keygen::kL + f204_sample_keygen::kK);
         ++nonce) {
        if (!std::fgets(line, sizeof(line), f)) {
            std::fprintf(stderr, "FAIL: missing poly nonce=%u\n", nonce);
            ++g_fails;
            break;
        }
        int32_t expect[f204_sample_keygen::kN];
        int32_t got[f204_sample_keygen::kN];
        if (!load_poly_line(line, nonce, expect)) {
            std::fprintf(stderr, "FAIL: parse poly nonce=%u\n", nonce);
            ++g_fails;
            break;
        }
        f204_sample_keygen::poly_uniform_eta2(got, rhoprime, nonce, shake256_squeeze_at, nullptr);
        for (int j = 0; j < f204_sample_keygen::kN; ++j) {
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
    const char *vec = "vectors_expand_s.txt";
    if (argc >= 2) {
        vec = argv[1];
    }

    expect(f204_sample_keygen::kEta == 2, "eta");
    expect(f204_sample_keygen::kK == 8 && f204_sample_keygen::kL == 7, "k,l");
    test_bounds_and_expand();
    test_vs_python_vectors(vec);

    if (g_fails != 0) {
        std::fprintf(stderr, "probe-f204-aiv-ntt-sample-keygen: %d failure(s)\n", g_fails);
        return 1;
    }
    std::printf("probe-f204-aiv-ntt-sample-keygen: PASS (ExpandS η=2 Host · aiv-ntt route)\n");
    return 0;
}
