/**
 * @file test_sign_host_44.cpp
 * @brief C-DSA44-SIGN-INTERNAL Host：ACVP Sign_internal（tg8+tg20 · σ=2420）。
 */
#include "f204_sign_internal_44/sign_host.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

int g_fails = 0;
static void expect(bool ok, const char *msg)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

static std::vector<uint8_t> hex_to_bytes(const std::string &hex)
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

int main(int argc, char **argv)
{
    expect(f204_sign_internal_44::kSigBytes == 2420, "sig bytes");
    expect(f204_sign_internal_44::kSkBytes == 2560, "sk bytes");
    expect(f204_sign_internal_44::kCtildeBytes == 32, "ctilde");

    const char *path = argc > 1 ? argv[1] : "vectors_sign_internal_44.txt";
    std::ifstream in(path);
    if (!in) {
        std::fprintf(stderr, "FAIL: open %s\n", path);
        return 1;
    }

    int nvec = 0;
    std::string tag;
    while (in >> tag) {
        if (tag != "VEC") {
            std::fprintf(stderr, "FAIL: expected VEC got %s\n", tag.c_str());
            return 1;
        }
        int tg = 0, tc = 0, mlen = 0;
        in >> tg >> tc >> mlen;
        std::string sk_hex, rnd_hex, msg_hex, sig_hex, junk;
        in >> junk;
        expect(junk == "SK", "SK tag");
        in >> sk_hex;
        in >> junk;
        expect(junk == "RND", "RND tag");
        in >> rnd_hex;
        in >> junk;
        expect(junk == "MSG", "MSG tag");
        in >> msg_hex;
        in >> junk;
        expect(junk == "SIG", "SIG tag");
        in >> sig_hex;

        auto sk = hex_to_bytes(sk_hex);
        auto rnd = hex_to_bytes(rnd_hex);
        auto msg = hex_to_bytes(msg_hex);
        auto sig_exp = hex_to_bytes(sig_hex);
        expect(sk.size() == f204_sign_internal_44::kSkBytes, "sk len");
        expect(rnd.size() == f204_sign_internal_44::kRndBytes, "rnd len");
        expect(static_cast<int>(msg.size()) == mlen, "msg len");
        expect(sig_exp.size() == f204_sign_internal_44::kSigBytes, "sig len");

        uint8_t sig[f204_sign_internal_44::kSigBytes];
        size_t siglen = 0;
        int rc = f204_sign_internal_44::sign_internal(sig, &siglen, msg.data(), msg.size(),
                                                      rnd.data(), sk.data());
        expect(rc == 0, "sign_internal rc");
        expect(siglen == f204_sign_internal_44::kSigBytes, "siglen out");
        expect(std::memcmp(sig, sig_exp.data(), f204_sign_internal_44::kSigBytes) == 0, "sig match");
        ++nvec;
        if (g_fails) {
            break;
        }
    }

    expect(nvec == 30, "expect 30 vectors (tg8+tg20)");
    if (g_fails) {
        std::fprintf(stderr, "probe-f204-aiv-ntt-sign-host-44: %d FAIL (%d vec)\n", g_fails, nvec);
        return 1;
    }
    std::printf("probe-f204-aiv-ntt-sign-host-44: PASS (%d vectors · σ=2420)\n", nvec);
    return 0;
}
