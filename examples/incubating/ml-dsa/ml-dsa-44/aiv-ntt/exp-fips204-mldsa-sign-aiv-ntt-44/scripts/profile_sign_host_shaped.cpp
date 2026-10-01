/**
 * Host 分项剖析（设备形状）：每轮现场 ExpandA，对齐 Device Sign 热路径结构。
 * 用法：在 probe 目录编译运行；输入用 device 探针的 input/。
 * 输出：[SIGN_HOST_PROFILE] 各段 ns 与占比；不冒充 SIM tick。
 */
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

extern "C" {
#include "params.h"
#include "poly.h"
#include "polyvec.h"
#include "packing.h"
#include "symmetric.h"
#include "fips202.h"
#include "reduce.h"
#include "rounding.h"
#include "ntt.h"
}

namespace {

using Clock = std::chrono::steady_clock;
using Ns = std::chrono::nanoseconds;

struct Acc {
    uint64_t expand_mask = 0;
    uint64_t ntt_y = 0;
    uint64_t expand_a = 0;
    uint64_t pointwise = 0;
    uint64_t intt_decomp = 0;
    uint64_t challenge = 0;
    uint64_t z_path = 0;
    uint64_t w0_path = 0;
    uint64_t hint_path = 0;
    uint64_t pack = 0;
    uint64_t setup = 0;
    int rounds = 0;
    int rej_z = 0, rej_w0 = 0, rej_ct0 = 0, rej_hint = 0;
};

struct Timer {
    Clock::time_point t0;
    explicit Timer() : t0(Clock::now()) {}
    uint64_t lap_ns()
    {
        const auto t1 = Clock::now();
        const uint64_t ns = static_cast<uint64_t>(std::chrono::duration_cast<Ns>(t1 - t0).count());
        t0 = t1;
        return ns;
    }
};

bool ReadBin(const char *path, void *dst, size_t n)
{
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        return false;
    }
    f.read(reinterpret_cast<char *>(dst), static_cast<std::streamsize>(n));
    return static_cast<size_t>(f.gcount()) == n;
}

void PrintPct(const char *name, uint64_t part, uint64_t total)
{
    const double pct = total ? (100.0 * static_cast<double>(part) / static_cast<double>(total)) : 0.0;
    std::printf("  %-12s %10.3f ms  %5.1f%%\n", name, part / 1e6, pct);
}

} // namespace

int main()
{
    uint8_t sk[CRYPTO_SECRETKEYBYTES];
    uint8_t rnd[RNDBYTES];
    uint8_t sig[CRYPTO_BYTES];
    uint32_t mlen = 0;
    if (!ReadBin("./input/sk.bin", sk, sizeof sk) || !ReadBin("./input/rnd.bin", rnd, sizeof rnd) ||
        !ReadBin("./input/mlen.bin", &mlen, 4)) {
        std::fprintf(stderr, "FAIL: read inputs (run from sign-device-44 after gen_data)\n");
        return 1;
    }
    std::vector<uint8_t> msg(mlen);
    if (!ReadBin("./input/msg.bin", msg.data(), mlen)) {
        std::fprintf(stderr, "FAIL: read msg.bin\n");
        return 1;
    }

    Acc acc;
    Timer wall;
    Timer t;

    uint8_t seedbuf[2 * SEEDBYTES + TRBYTES + 2 * CRHBYTES];
    uint8_t *rho = seedbuf;
    uint8_t *tr = rho + SEEDBYTES;
    uint8_t *key = tr + TRBYTES;
    uint8_t *mu = key + SEEDBYTES;
    uint8_t *rhoprime = mu + CRHBYTES;
    polyvecl s1, y, z;
    polyveck t0, s2, w1, w0, h;
    poly cp;
    shake256incctx state;
    uint16_t nonce = 0;

    unpack_sk(rho, tr, key, &t0, &s1, &s2, sk);
    shake256_inc_init(&state);
    shake256_inc_absorb(&state, tr, TRBYTES);
    shake256_inc_absorb(&state, msg.data(), mlen);
    shake256_inc_finalize(&state);
    shake256_inc_squeeze(mu, CRHBYTES, &state);
    shake256_inc_ctx_reset(&state);
    shake256_inc_absorb(&state, key, SEEDBYTES);
    shake256_inc_absorb(&state, rnd, RNDBYTES);
    shake256_inc_absorb(&state, mu, CRHBYTES);
    shake256_inc_finalize(&state);
    shake256_inc_squeeze(rhoprime, CRHBYTES, &state);

    // Device 形状：s1/s2/t0 预 NTT（Host 参考实现在环外；与 Device UnpackSkNtt 对齐）
    polyvecl_ntt(&s1);
    polyveck_ntt(&s2);
    polyveck_ntt(&t0);
    acc.setup = t.lap_ns();

rej:
    ++acc.rounds;
    t.lap_ns();
    polyvecl_uniform_gamma1(&y, rhoprime, nonce++);
    acc.expand_mask += t.lap_ns();

    z = y;
    polyvecl_ntt(&z);
    acc.ntt_y += t.lap_ns();

    // 现场 ExpandA + 点积（对齐 Device）
    for (int i = 0; i < K; ++i) {
        poly accp;
        for (int j = 0; j < N; ++j) {
            accp.coeffs[j] = 0;
        }
        for (int j = 0; j < L; ++j) {
            poly a;
            const uint16_t aNonce = static_cast<uint16_t>((i << 8) + j);
            t.lap_ns();
            poly_uniform(&a, rho, aNonce);
            acc.expand_a += t.lap_ns();
            t.lap_ns();
            for (int c = 0; c < N; ++c) {
                accp.coeffs[c] =
                    accp.coeffs[c] +
                    montgomery_reduce(static_cast<int64_t>(a.coeffs[c]) *
                                      static_cast<int64_t>(z.vec[j].coeffs[c]));
            }
            acc.pointwise += t.lap_ns();
        }
        for (int c = 0; c < N; ++c) {
            accp.coeffs[c] = reduce32(accp.coeffs[c]);
        }
        t.lap_ns();
        poly_invntt_tomont(&accp);
        poly_caddq(&accp);
        poly_decompose(&w1.vec[i], &w0.vec[i], &accp);
        acc.intt_decomp += t.lap_ns();
    }

    t.lap_ns();
    polyveck_pack_w1(sig, &w1);
    shake256_inc_ctx_reset(&state);
    shake256_inc_absorb(&state, mu, CRHBYTES);
    shake256_inc_absorb(&state, sig, K * POLYW1_PACKEDBYTES);
    shake256_inc_finalize(&state);
    shake256_inc_squeeze(sig, CTILDEBYTES, &state);
    poly_challenge(&cp, sig);
    poly_ntt(&cp);
    acc.challenge += t.lap_ns();

    t.lap_ns();
    polyvecl_pointwise_poly_montgomery(&z, &cp, &s1);
    polyvecl_invntt_tomont(&z);
    polyvecl_add(&z, &z, &y);
    polyvecl_reduce(&z);
    acc.z_path += t.lap_ns();
    if (polyvecl_chknorm(&z, GAMMA1 - BETA)) {
        ++acc.rej_z;
        goto rej;
    }

    t.lap_ns();
    polyveck_pointwise_poly_montgomery(&h, &cp, &s2);
    polyveck_invntt_tomont(&h);
    polyveck_sub(&w0, &w0, &h);
    polyveck_reduce(&w0);
    acc.w0_path += t.lap_ns();
    if (polyveck_chknorm(&w0, GAMMA2 - BETA)) {
        ++acc.rej_w0;
        goto rej;
    }

    t.lap_ns();
    polyveck_pointwise_poly_montgomery(&h, &cp, &t0);
    polyveck_invntt_tomont(&h);
    polyveck_reduce(&h);
    if (polyveck_chknorm(&h, GAMMA2)) {
        ++acc.rej_ct0;
        acc.hint_path += t.lap_ns();
        goto rej;
    }
    polyveck_add(&w0, &w0, &h);
    unsigned n = polyveck_make_hint(&h, &w0, &w1);
    acc.hint_path += t.lap_ns();
    if (n > OMEGA) {
        ++acc.rej_hint;
        goto rej;
    }

    t.lap_ns();
    pack_sig(sig, sig, &z, &h);
    acc.pack += t.lap_ns();
    shake256_inc_ctx_release(&state);

    const uint64_t total = wall.lap_ns();
    const uint64_t accounted = acc.setup + acc.expand_mask + acc.ntt_y + acc.expand_a + acc.pointwise +
                               acc.intt_decomp + acc.challenge + acc.z_path + acc.w0_path +
                               acc.hint_path + acc.pack;

    std::printf("[SIGN_HOST_PROFILE] mode=device-shaped (ExpandA per round)\n");
    std::printf("[SIGN_HOST_PROFILE] rounds=%d rej_z=%d rej_w0=%d rej_ct0=%d rej_hint=%d\n",
                acc.rounds, acc.rej_z, acc.rej_w0, acc.rej_ct0, acc.rej_hint);
    std::printf("[SIGN_HOST_PROFILE] expandA_polys=%d (=K*L*rounds)\n", K * L * acc.rounds);
    std::printf("[SIGN_HOST_PROFILE] wall=%.3f ms  accounted=%.3f ms\n", total / 1e6, accounted / 1e6);
    PrintPct("setup", acc.setup, accounted);
    PrintPct("expand_mask", acc.expand_mask, accounted);
    PrintPct("ntt_y", acc.ntt_y, accounted);
    PrintPct("expand_a", acc.expand_a, accounted);
    PrintPct("pointwise", acc.pointwise, accounted);
    PrintPct("intt_decomp", acc.intt_decomp, accounted);
    PrintPct("challenge", acc.challenge, accounted);
    PrintPct("z_path", acc.z_path, accounted);
    PrintPct("w0_path", acc.w0_path, accounted);
    PrintPct("hint_path", acc.hint_path, accounted);
    PrintPct("pack", acc.pack, accounted);

    // 对照：Host 参考「ExpandA 一次」若 rounds>1 的节省上界
    if (acc.rounds > 1 && acc.expand_a > 0) {
        const uint64_t once = acc.expand_a / static_cast<uint64_t>(acc.rounds);
        const uint64_t saved = acc.expand_a - once;
        std::printf("[SIGN_HOST_PROFILE] expand_a_if_cached_once≈%.3f ms  potential_save≈%.3f ms (%.1f%% of accounted)\n",
                    once / 1e6, saved / 1e6,
                    100.0 * static_cast<double>(saved) / static_cast<double>(accounted));
    }
    return 0;
}
