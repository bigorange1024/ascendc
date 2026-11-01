/**
 * @file fips203_device_sha3.hpp
 * @brief AI Core 标量 SHA3/SHAKE（Keccak-f[1600]；语义对齐 thirdparty/tiny_sha3/sha3.c）。
 *
 * 用途：FIPS203 G(d||k) SHA3-512、Derand SHA3-256、KEM H(ek) 等须在设备 AIV 标量路径完成的原语。
 * 禁止用 Host Python/tiny_sha3 替代设备路径上的 ρ/σ 生成。
 *
 * KEM KeyGen / Encaps / Decaps 调用点（经 f203_se_device_keccak.hpp）：
 *   - mdlen=32：H(ek)、derand 等 SHA3-256
 *   - mdlen=64：G(d||k) 等 SHA3-512
 * 替换时保持 Sha3OneShot / Shake256OneShot / Shake128OneShot 语义。
 * 2026-09-21：R4 OPT 回灌 + 保留现网 Shake128OneShot（aiv SampleNTT）。
 *
 * --- 【通用最佳实践 · SHA3-256/512 标量 oneshot】可回灌 ascendc（R4 刷新）---
 *   1) XorBytes / XorFullRateLanes：满 8B 亦 LoadPartialLane（禁栈缓冲 reinterpret u64）
 *   2) Sha3OneShot：a[0..24] 展开清零（通用 pad = rate-1，禁止硬编码）
 *   3) mdlen==32/64：按 lane 小端字节写出摘要（禁 u64 直写 md[]）
 *   4) 满 rate 吸收走 XorFullRateLanes；尾块 rem>0 才 XorBytes
 *   5) Sha3OneShot 置换：PermuteFast（G1 r4-1）
 *   6) 2026-11-01：修 SIM Encaps H(ek)/G 因未对齐 u64 宽读/写稳定错 K
 * 勿使用 G1 toy 硬编码 padLane=16 版本（仅 mdlen=32 正确）。
 * 勿把 XorFullRateLanes 外推到 SHAKE（G2 r4r4 长消息 worse）。
 */
#pragma once

#include "keccak_f1600.h"

namespace F203SeDeviceKeccak {

/** SHAKE128 rate = 168 = 200 - 2*16（FIPS 202）；域分隔后缀 0x1F。 */
constexpr uint32_t SHAKE128_RATE = 168U;
/** SHAKE256 rate = 136 = 200 - 2*32；域分隔后缀 0x1F。 */
constexpr uint32_t SHAKE256_RATE = 136U;

/** 不足 8B 的尾部按小端拼成一个 lane。 */
__aicore__ inline uint64_t LoadPartialLane(const uint8_t *p, uint32_t n)
{
    uint64_t v = 0;
    for (uint32_t i = 0; i < n; ++i) {
        v |= static_cast<uint64_t>(p[i]) << (8U * i);
    }
    return v;
}

/**
 * 吸收异或：满 8B 亦走 LoadPartialLane（字节拼 lane）。
 * 2026-11-01：禁对栈上 in[] 做 reinterpret u64 宽读——SIM 上未对齐时
 * Encaps H(ek)（800B SHA3-256）会稳定错 K；KeyGen 短消息偶发「看起来绿」。
 */
__aicore__ inline void XorBytes(uint64_t a[25], const uint8_t *p, uint32_t n)
{
    uint32_t lane = 0;
    while (n >= 8U) {
        a[lane] ^= LoadPartialLane(p, 8U);
        p += 8U;
        n -= 8U;
        ++lane;
    }
    if (n > 0U) {
        a[lane] ^= LoadPartialLane(p, n);
    }
}

/**
 * 满 rate 块吸收：按 nLanes=rate/8 逐 lane LoadPartialLane（对齐安全）。
 */
__aicore__ inline void XorFullRateLanes(uint64_t a[25], const uint8_t *p, uint32_t nLanes)
{
    for (uint32_t lane = 0; lane < nLanes; ++lane) {
        a[lane] ^= LoadPartialLane(p + lane * 8U, 8U);
    }
}

__aicore__ inline void StoreOutputBytes(uint8_t *dst, const uint64_t a[25], uint32_t offset, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t pos = offset + i;
        const uint32_t lane = pos / 8U;
        const uint32_t shift = (pos % 8U) * 8U;
        dst[i] = static_cast<uint8_t>((a[lane] >> shift) & 0xffU);
    }
}

/** FIPS SHA3 oneshot：mdlen=32 → SHA3-256；mdlen=64 → SHA3-512。 */
__aicore__ inline void Sha3OneShot(uint8_t *md, int mdlen, const uint8_t *in, uint32_t inlen)
{
    const uint32_t rate = static_cast<uint32_t>(200 - 2 * mdlen);
    uint64_t a[25];
    /* 展开清零：相对 for 循环在 SIM 上更易出 tick 收益；pad 仍按 rate 通用计算 */
    a[0] = 0;
    a[1] = 0;
    a[2] = 0;
    a[3] = 0;
    a[4] = 0;
    a[5] = 0;
    a[6] = 0;
    a[7] = 0;
    a[8] = 0;
    a[9] = 0;
    a[10] = 0;
    a[11] = 0;
    a[12] = 0;
    a[13] = 0;
    a[14] = 0;
    a[15] = 0;
    a[16] = 0;
    a[17] = 0;
    a[18] = 0;
    a[19] = 0;
    a[20] = 0;
    a[21] = 0;
    a[22] = 0;
    a[23] = 0;
    a[24] = 0;

    /* 满 rate 块：与尾块分离；置换用 PermuteFast（R4 通用刷新） */
    const uint32_t rateLanes = rate / 8U;
    uint32_t offset = 0;
    while (offset + rate <= inlen) {
        XorFullRateLanes(a, in + offset, rateLanes);
        KeccakF1600Kernel::PermuteFast(a);
        offset += rate;
    }

    const uint32_t rem = inlen - offset;
    if (rem > 0U) {
        XorBytes(a, in + offset, rem);
    }

    /* SHA3 域分隔后缀 0x06（区别于 SHAKE 的 0x1f） */
    const uint32_t suffixLane = rem / 8U;
    const uint32_t suffixShift = (rem % 8U) * 8U;
    a[suffixLane] ^= static_cast<uint64_t>(0x06U) << suffixShift;

    /* 多速率填充最高位 0x80：必须用 rate-1，勿写死 lane（mdlen=64 时 rate=72） */
    const uint32_t padPos = rate - 1U;
    const uint32_t padLane = padPos / 8U;
    const uint32_t padShift = (padPos % 8U) * 8U;
    a[padLane] ^= static_cast<uint64_t>(0x80U) << padShift;

    KeccakF1600Kernel::PermuteFast(a);

    if (mdlen == 32) {
        /* SHA3-256：4 个 lane 按小端拆字节写出 */
        for (int lane = 0; lane < 4; ++lane) {
            const uint64_t v = a[lane];
            uint8_t *p = md + lane * 8;
            p[0] = static_cast<uint8_t>(v & 0xffU);
            p[1] = static_cast<uint8_t>((v >> 8) & 0xffU);
            p[2] = static_cast<uint8_t>((v >> 16) & 0xffU);
            p[3] = static_cast<uint8_t>((v >> 24) & 0xffU);
            p[4] = static_cast<uint8_t>((v >> 32) & 0xffU);
            p[5] = static_cast<uint8_t>((v >> 40) & 0xffU);
            p[6] = static_cast<uint8_t>((v >> 48) & 0xffU);
            p[7] = static_cast<uint8_t>((v >> 56) & 0xffU);
        }
    } else if (mdlen == 64) {
        /* SHA3-512：按字节写出（禁 u64 直写未对齐 md[]；SIM Encaps G 同根因） */
        for (int lane = 0; lane < 8; ++lane) {
            const uint64_t v = a[lane];
            uint8_t *p = md + lane * 8;
            p[0] = static_cast<uint8_t>(v & 0xffU);
            p[1] = static_cast<uint8_t>((v >> 8) & 0xffU);
            p[2] = static_cast<uint8_t>((v >> 16) & 0xffU);
            p[3] = static_cast<uint8_t>((v >> 24) & 0xffU);
            p[4] = static_cast<uint8_t>((v >> 32) & 0xffU);
            p[5] = static_cast<uint8_t>((v >> 40) & 0xffU);
            p[6] = static_cast<uint8_t>((v >> 48) & 0xffU);
            p[7] = static_cast<uint8_t>((v >> 56) & 0xffU);
        }
    } else {
        for (int i = 0; i < mdlen; ++i) {
            const uint32_t lane = static_cast<uint32_t>(i) / 8U;
            const uint32_t shift = (static_cast<uint32_t>(i) % 8U) * 8U;
            md[i] = static_cast<uint8_t>((a[lane] >> shift) & 0xffU);
        }
    }
}

/** SHAKE256 oneshot（设备侧少量调用）；吸收共享上面的 u64 XorBytes。 */
__aicore__ inline void Shake256OneShot(uint8_t *out, uint32_t outlen, const uint8_t *in, uint32_t inlen)
{
    uint64_t a[25];
    for (int i = 0; i < 25; ++i) {
        a[i] = 0;
    }

    uint32_t offset = 0;
    while (offset + SHAKE256_RATE <= inlen) {
        XorBytes(a, in + offset, SHAKE256_RATE);
        KeccakF1600Kernel::PermuteChain(a);
        offset += SHAKE256_RATE;
    }

    const uint32_t rem = inlen - offset;
    XorBytes(a, in + offset, rem);

    const uint32_t suffixLane = rem / 8U;
    const uint32_t suffixShift = (rem % 8U) * 8U;
    a[suffixLane] ^= static_cast<uint64_t>(0x1fU) << suffixShift;

    const uint32_t padPos = SHAKE256_RATE - 1U;
    const uint32_t padLane = padPos / 8U;
    const uint32_t padShift = (padPos % 8U) * 8U;
    a[padLane] ^= static_cast<uint64_t>(0x80U) << padShift;

    KeccakF1600Kernel::PermuteChain(a);

    uint32_t produced = 0;
    while (produced < outlen) {
        uint32_t chunk = outlen - produced;
        if (chunk > SHAKE256_RATE) {
            chunk = SHAKE256_RATE;
        }
        StoreOutputBytes(out + produced, a, 0, chunk);
        produced += chunk;
        if (produced < outlen) {
            KeccakF1600Kernel::PermuteChain(a);
        }
    }
}

/**
 * SHAKE128 一次吸收 + 挤出 outlen 字节（后缀 0x1F，rate=168）。
 * 用途：FIPS 203 Alg.7 SampleNTT — XOF(ρ‖j‖i) 挤出 672B 再拒绝采样。
 * 实现与 Shake256OneShot 同构，仅 rate 不同；禁止改用 SHA3 定长后缀 0x06。
 */
__aicore__ inline void Shake128OneShot(uint8_t *out, uint32_t outlen, const uint8_t *in, uint32_t inlen)
{
    uint64_t a[25];
    for (int i = 0; i < 25; ++i) {
        a[i] = 0;
    }

    uint32_t offset = 0;
    while (offset + SHAKE128_RATE <= inlen) {
        XorBytes(a, in + offset, SHAKE128_RATE);
        KeccakF1600Kernel::PermuteChain(a);
        offset += SHAKE128_RATE;
    }

    const uint32_t rem = inlen - offset;
    XorBytes(a, in + offset, rem);

    // SHAKE 域分隔：末块末字节位图 0x1F（非 SHA3 的 0x06）
    const uint32_t suffixLane = rem / 8U;
    const uint32_t suffixShift = (rem % 8U) * 8U;
    a[suffixLane] ^= static_cast<uint64_t>(0x1fU) << suffixShift;

    const uint32_t padPos = SHAKE128_RATE - 1U;
    const uint32_t padLane = padPos / 8U;
    const uint32_t padShift = (padPos % 8U) * 8U;
    a[padLane] ^= static_cast<uint64_t>(0x80U) << padShift;

    KeccakF1600Kernel::PermuteChain(a);

    uint32_t produced = 0;
    while (produced < outlen) {
        uint32_t chunk = outlen - produced;
        if (chunk > SHAKE128_RATE) {
            chunk = SHAKE128_RATE;
        }
        StoreOutputBytes(out + produced, a, 0, chunk);
        produced += chunk;
        if (produced < outlen) {
            KeccakF1600Kernel::PermuteChain(a);
        }
    }
}

}  // namespace F203SeDeviceKeccak
