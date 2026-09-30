/**
 * @file test_verify_host_65.cpp
 * @brief C-DSA65-VERIFY-INTERNAL Host：ACVP Verify_internal（无 Alg.3）· ML-DSA-65。
 */
#include "f204_verify_internal_65/verify_host.hpp"

#include <cstdint>
#include <cstdio>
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
    const char *path = argc > 1 ? argv[1] : "vectors_verify_internal_65.txt";
    std::ifstream in(path);
    if (!in) {
        std::fprintf(stderr, "FAIL: open %s\n", path);
        return 1;
    }

    int nvec = 0;
    int n_accept = 0;
    int n_reject = 0;
    std::string tag;
    while (in >> tag) {
        if (tag != "VEC") {
            std::fprintf(stderr, "FAIL: expected VEC got %s\n", tag.c_str());
            return 1;
        }
        int tg = 0, tc = 0, mlen = 0, expect_pass = 0;
        in >> tg >> tc >> mlen >> expect_pass;
        std::string pk_hex, msg_hex, sig_hex, junk;
        in >> junk;
        expect(junk == "PK", "PK tag");
        in >> pk_hex;
        in >> junk;
        expect(junk == "MSG", "MSG tag");
        in >> msg_hex;
        in >> junk;
        expect(junk == "SIG", "SIG tag");
        in >> sig_hex;

        auto pk = hex_to_bytes(pk_hex);
        auto msg = hex_to_bytes(msg_hex);
        auto sig = hex_to_bytes(sig_hex);
        expect(pk.size() == f204_verify_internal_65::kPkBytes, "pk len");
        expect(static_cast<int>(msg.size()) == mlen, "msg len");
        expect(sig.size() == f204_verify_internal_65::kSigBytes, "sig len");

        int rc = f204_verify_internal_65::verify_internal(sig.data(), msg.data(), msg.size(),
                                                          pk.data());
        if (expect_pass) {
            expect(rc == 0, "expect accept");
            if (rc == 0) {
                ++n_accept;
            }
        } else {
            expect(rc != 0, "expect reject");
            if (rc != 0) {
                ++n_reject;
            }
        }
        ++nvec;
        (void)tg;
        (void)tc;
    }

    expect(nvec == 15, "expect 15 vectors (tg10)");
    expect(n_accept == 3, "expect 3 accept");
    expect(n_reject == 12, "expect 12 reject");
    if (g_fails) {
        std::fprintf(stderr, "test_verify_host_65: %d FAIL (%d vec)\n", g_fails, nvec);
        return 1;
    }
    std::printf("test_verify_host_65: PASS (%d vectors · accept=%d reject=%d)\n", nvec, n_accept,
                n_reject);
    return 0;
}
