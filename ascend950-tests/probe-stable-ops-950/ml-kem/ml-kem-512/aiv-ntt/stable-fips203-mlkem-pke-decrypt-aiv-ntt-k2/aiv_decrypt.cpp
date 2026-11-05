/**
 * @file aiv_decrypt.cpp
 * @brief AD-D：ML-KEM-512 单 AIV 单 launch 全 AscendC Decrypt（FIPS 203 Alg.15）。
 *
 * 流水线（同 launch）：
 // —— 3) ByteDecode：c→(u,v)；dk→ŝ ——
 *   (a) ŝ ← ByteDecode₁₂(dk_pke)
 *   (b) u ← Decompress₁₀(ByteDecode₁₀(c₁))；v ← Decompress₄(ByteDecode₄(c₂))
 *   (c) û ← NTT(u)；ŵ ← Σ_j ŝ_j⊙û_j；w ← INTT(ŵ)
 // —— 6) Compress→m ——
 *   (d) m ← ByteEncode₁(Compress₁(v−w))
 *
 * Host 仅喂 dk_pke|c + NTT 常量表；workspace 由设备写。
 * 约束：KERNEL_TYPE_AIV_ONLY、blockDim=1、禁 Cube/CrossCore。
 */
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-pke-decrypt-aiv-ntt-k2/aiv_decrypt.cpp
 * 角色：ML-KEM-512 PKE Decrypt（FIPS 203 Alg.15） · 路线 aiv-ntt（k=2，η1=3）。
 * I/O 字节（FIPS 203）：ek_pke=800 dk_pke=768 ek_kem=800 dk_kem=1632 c=768。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "constants.hpp"
#include "tables.hpp"
#include "f203_byte_codec/byte_decode12_vec.hpp"

using namespace AscendC;
using namespace aiv_kem;

namespace {
constexpr int K = 2;
constexpr int N = 256;
constexpr int kQ = 3329;
constexpr int DK_BYTES = 768;
constexpr int CT_BYTES = 768;
constexpr int U_BYTES = 640;
constexpr int V_BYTES = 128;
constexpr int POLY_DU_BYTES = 320; // du=10 → 10*256/8
constexpr int DU = 10;
constexpr int DV = 4;
constexpr int M_BYTES = 32;
}  // namespace

class AivDecrypt {
public:
    /**
     * @param dkGm    dk_pke[768]
     * @param cGm     c[768]
     * @param roots…gamma  NTT/INTT/basemul 表
     * @param sHat…wGm     workspace
     * @param mGm     输出 m[32]
     */
    __aicore__ inline void Run(GM_ADDR dkGm, GM_ADDR cGm, GM_ADDR rootsGm, GM_ADDR mapGm,
                               GM_ADDR invRootsGm, GM_ADDR invMapGm, GM_ADDR gammaGm,
                               GM_ADDR sHatGm, GM_ADDR uGm, GM_ADDR vGm, GM_ADDR uHatGm,
                               GM_ADDR wHatGm, GM_ADDR wGm, GM_ADDR mGm)
    {
        // 【注释补强 · 2026-09-19 · aiv 分段】
        // 单 AIV / blockDim=1；禁 Cube/CrossCore；中间态仅 UB/GM workspace。
        // —— UB/Que 缓冲池初始化（单 poly / 表 / workspace；尺寸随 k 与算法变）——
        pipe.InitBuffer(dataBuf, 1024);
        pipe.InitBuffer(packBuf, 1024);
        pipe.InitBuffer(tBuf, 1024);
        // —— 1) UB/Que 缓冲池 ——
        pipe.InitBuffer(sBuf, 1024);
        pipe.InitBuffer(a0Buf, 512);
        pipe.InitBuffer(a1Buf, 512);
        pipe.InitBuffer(b0Buf, 512);
        pipe.InitBuffer(b1Buf, 512);
        pipe.InitBuffer(h0Buf, 512);
        pipe.InitBuffer(h1Buf, 512);
        pipe.InitBuffer(rootBuf, kKemRootWords * 4);
        pipe.InitBuffer(invRootBuf, kKemRootWords * 4);
        pipe.InitBuffer(mapBuf, kMapWords * 4);
        pipe.InitBuffer(invMapBuf, kMapWords * 4);
        pipe.InitBuffer(gammaBuf, 512);
        pipe.InitBuffer(evenMapBuf, 512);
        pipe.InitBuffer(oddMapBuf, 512);
        pipe.InitBuffer(packMapBuf, 1024);
        pipe.InitBuffer(accBuf, 1024);
        pipe.InitBuffer(tmpBuf, 1024);
        pipe.InitBuffer(bytesBuf, POLY_DU_BYTES);
        pipe.InitBuffer(msgBuf, M_BYTES);

        auto data = dataBuf.Get<int32_t>();
        auto spare = packBuf.Get<int32_t>();
        auto rt = rootBuf.Get<int32_t>();
        auto irt = invRootBuf.Get<int32_t>();
        auto map = mapBuf.Get<uint32_t>();
        auto imap = invMapBuf.Get<uint32_t>();
        auto gamma = gammaBuf.Get<int32_t>();
        auto ge = evenMapBuf.Get<uint32_t>();
        auto go = oddMapBuf.Get<uint32_t>();
        auto gp = packMapBuf.Get<uint32_t>();
        auto acc = accBuf.Get<int32_t>();
        auto tmp = tmpBuf.Get<int32_t>();

        GlobalTensor<int32_t> sG, uG, vG, uHatG, wHatG, wG, rootsG, invRootsG, gammaG;
        GlobalTensor<uint32_t> mapG, invMapG;
        GlobalTensor<uint8_t> dkG, cG, mG;

        sG.// —— 绑定 GlobalTensor（GM 视图；长度按 FIPS 字节/系数）——
        SetGlobalBuffer((__gm__ int32_t *)sHatGm, K * N);
        uG.SetGlobalBuffer((__gm__ int32_t *)uGm, K * N);
        // —— 2) 绑定 dk/c / workspace / m ——
        vG.SetGlobalBuffer((__gm__ int32_t *)vGm, N);
        uHatG.SetGlobalBuffer((__gm__ int32_t *)uHatGm, K * N);
        wHatG.SetGlobalBuffer((__gm__ int32_t *)wHatGm, N);
        wG.SetGlobalBuffer((__gm__ int32_t *)wGm, N);
        rootsG.SetGlobalBuffer((__gm__ int32_t *)rootsGm, kKemRootWords);
        invRootsG.SetGlobalBuffer((__gm__ int32_t *)invRootsGm, kKemRootWords);
        mapG.SetGlobalBuffer((__gm__ uint32_t *)mapGm, kMapWords);
        invMapG.SetGlobalBuffer((__gm__ uint32_t *)invMapGm, kMapWords);
        gammaG.SetGlobalBuffer((__gm__ int32_t *)gammaGm, 128);
        dkG.SetGlobalBuffer((__gm__ uint8_t *)dkGm, DK_BYTES);
        cG.SetGlobalBuffer((__gm__ uint8_t *)cGm, CT_BYTES);
        mG.SetGlobalBuffer((__gm__ uint8_t *)mGm, M_BYTES);

        DataCopy(rt, rootsG, kKemRootWords);
        DataCopy(irt, invRootsG, kKemRootWords);
        DataCopy(map, mapG, kMapWords);
        DataCopy(imap, invMapG, kMapWords);
        DataCopy(gamma, gammaG, 128);
        for (int i = 0; i < 128; ++i) {
            ge.SetValue(i, static_cast<uint32_t>(8 * i));
            go.SetValue(i, static_cast<uint32_t>(8 * i + 4));
        }
        for (int i = 0; i < 256; ++i) {
            if ((i & 1) == 0) {
                gp.SetValue(i, static_cast<uint32_t>(4 * (i / 2)));
            } else {
                gp.SetValue(i, static_cast<uint32_t>(4 * (128 + i / 2)));
            }
        }
        PipeBarrier<PIPE_ALL>();

        // —— (a) ŝ ← ByteDecode₁₂(dk) ——
        {
            const __gm__ uint8_t *dkBase = (__gm__ uint8_t *)dkGm;
            for (int p = 0; p < K; ++p) {
                f203_byte_codec::poly_byte_decode12_scalar_gm(data, dkBase + p * 384, N);
                PipeBarrier<PIPE_ALL>();
                DataCopy(sG[p * N], data, N);
                PipeBarrier<PIPE_ALL>();
            }
        }

        // —— (b) u/v ← Decode+Decompress ——
        {
            auto bytes = bytesBuf.Get<uint8_t>();
            for (int p = 0; p < K; ++p) {
                DataCopy(bytes, cG[p * POLY_DU_BYTES], POLY_DU_BYTES);
                PipeBarrier<PIPE_ALL>();
                ByteDecodeD(data, bytes, DU);
                for (int i = 0; i < N; ++i) {
                    data.SetValue(i, DecompressD(data.GetValue(i), DU));
                }
                PipeBarrier<PIPE_ALL>();
                DataCopy(uG[p * N], data, N);
                PipeBarrier<PIPE_ALL>();
            }
            DataCopy(bytes, cG[U_BYTES], V_BYTES);
            PipeBarrier<PIPE_ALL>();
            ByteDecodeD(data, bytes, DV);
            for (int i = 0; i < N; ++i) {
                data.SetValue(i, DecompressD(data.GetValue(i), DV));
            }
            PipeBarrier<PIPE_ALL>();
            DataCopy(vG, data, N);
            PipeBarrier<PIPE_ALL>();
        }

        // —— (c) û ← NTT(u)；ŵ ← Σ ŝ⊙û；w ← INTT(ŵ) ——
        for (int j = 0; j < K; ++j) {
            DataCopy(data, uG[j * N], N);
            PipeBarrier<PIPE_ALL>();
            FwdNtt(data, spare, rt, map);
            PipeBarrier<PIPE_ALL>();
            DataCopy(uHatG[j * N], data, N);
            PipeBarrier<PIPE_ALL>();
        }
        // 950PR Fix-D1：单次 ⟨ŝ,û⟩ Basemul/InvNtt 首用冷路径会弄脏整段 m。
        {
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_ALL>();
            DataCopy(data, sG[0], N);
            DataCopy(tmp, uHatG[0], N);
            PipeBarrier<PIPE_ALL>();
            BasemulAdd(acc, data, tmp, gamma, ge, go, gp, spare);
            PipeBarrier<PIPE_ALL>();
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_ALL>();
            InvNtt(acc, spare, irt, imap);
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_ALL>();
        }
        Duplicate(acc, 0, N);
        PipeBarrier<PIPE_ALL>();
        for (int j = 0; j < K; ++j) {
            DataCopy(data, sG[j * N], N);
            DataCopy(tmp, uHatG[j * N], N);
            PipeBarrier<PIPE_ALL>();
            // —— 5) w←v−INTT(ŝ∘û) ——
            BasemulAdd(acc, data, tmp, gamma, ge, go, gp, spare);
            PipeBarrier<PIPE_V>();
        }
        BarrettCanonical(acc);
        PipeBarrier<PIPE_V>();
        DataCopy(wHatG, acc, N);
        PipeBarrier<PIPE_ALL>();
        InvNtt(acc, spare, irt, imap);
        PipeBarrier<PIPE_V>();
        DataCopy(wG, acc, N);
        PipeBarrier<PIPE_ALL>();

        // —— (d) m ← Compress₁(v−w) ——
        {
            DataCopy(tmp, vG, N);
            PipeBarrier<PIPE_ALL>();
            auto msg = msgBuf.Get<uint8_t>();
            for (int i = 0; i < M_BYTES; ++i) {
                msg.SetValue(i, 0);
            }
            for (int i = 0; i < N; ++i) {
                int32_t vv = tmp.GetValue(i);
                int32_t ww = acc.GetValue(i);
                int64_t diff = static_cast<int64_t>(vv) - static_cast<int64_t>(ww);
                diff %= kQ;
                if (diff < 0) {
                    diff += kQ;
                }
                int32_t bit = Compress1(static_cast<int32_t>(diff));
                if (bit) {
                    uint8_t b = msg.GetValue(i >> 3);
                    msg.SetValue(i >> 3, static_cast<uint8_t>(b | (1u << (i & 7))));
                }
            }
            PipeBarrier<PIPE_ALL>();
            DataCopy(mG, msg, M_BYTES);
            PipeBarrier<PIPE_ALL>();
        }
        (void)dkG;
    }

private:
    /** Alg.6 ByteDecode_d：UB 字节流 → N 个 d-bit 整数（LSB-first）。 */
    __aicore__ inline void ByteDecodeD(LocalTensor<int32_t> out, LocalTensor<uint8_t> bytes,
                                       int d)
    {
        for (int i = 0; i < N; ++i) {
            int32_t v = 0;
            for (int j = 0; j < d; ++j) {
                int bitIdx = i * d + j;
                uint8_t b = bytes.GetValue(bitIdx / 8);
                v |= static_cast<int32_t>(((b >> (bitIdx % 8)) & 1u) << j);
            }
            out.SetValue(i, v);
        }
    }

    /** Decompress_d：(c·q + 2^{d-1}) >> d。 */
    __aicore__ inline int32_t DecompressD(int32_t c, int d)
    {
        return (c * kQ + (1 << (d - 1))) >> d;
    }

    /**
     * Compress₁：Barrett 路径对齐 liboqs / host golden_m（常数 1290168）。
     * 背景：与 ((2x+q/2)//q)%2 在 [0,q) 全量一致。
     */
    __aicore__ inline int32_t Compress1(int32_t u)
    {
        int64_t x = static_cast<int64_t>(u) % kQ;
        if (x < 0) {
            x += kQ;
        }
        uint32_t d0 = static_cast<uint32_t>((x * 1290168LL) & 0xFFFFFFFFULL);
        return static_cast<int32_t>(((d0 + (1u << 30)) & 0xFFFFFFFFu) >> 31);
    }

    __aicore__ inline void Butterfly(LocalTensor<int32_t> a, LocalTensor<int32_t> b,
                                     LocalTensor<int32_t> rt, int stage)
    {
        auto t = tBuf.Get<int32_t>();
        auto s = sBuf.Get<int32_t>();
        Mul(t, b, rt[stage * 128], 128);
        Muls(s, t, -3327, 128);
        ShiftLeft(s, s, 16, 128);
        ShiftRight(s, s, 16, 128);
        Muls(s, s, 3329, 128);
        Sub(t, t, s, 128);
        ShiftRight(t, t, 16, 128);
        Sub(b, a, t, 128);
        Add(a, a, t, 128);
    }

    __aicore__ inline void FwdNtt(LocalTensor<int32_t> data, LocalTensor<int32_t> spare,
                                  LocalTensor<int32_t> rt, LocalTensor<uint32_t> map)
    {
        int ping = 0;
        for (int stage = 0; stage < 7; ++stage) {
            if (stage == 0) {
                Butterfly(data, data[128], rt, stage);
            } else {
                LocalTensor<int32_t> src = (ping == 0) ? data : spare;
                LocalTensor<int32_t> dst = (ping == 0) ? spare : data;
                Gather(dst, src, map[(stage - 1) * 256], 0U, 256);
                Butterfly(dst, dst[128], rt, stage);
                ping ^= 1;
            }
        }
        LocalTensor<int32_t> src = (ping == 0) ? data : spare;
        LocalTensor<int32_t> dst = (ping == 0) ? spare : data;
        Gather(dst, src, map[6 * 256], 0U, 256);
        ping ^= 1;
        LocalTensor<int32_t> cur = (ping == 0) ? data : spare;
        BarrettCanonical(cur);
        if (ping != 0) {
            DataCopy(data, spare, 256);
        }
    }

    __aicore__ inline void InvNtt(LocalTensor<int32_t> data, LocalTensor<int32_t> spare,
                                  LocalTensor<int32_t> irt, LocalTensor<uint32_t> imap)
    {
        auto t = tBuf.Get<int32_t>();
        auto s = sBuf.Get<int32_t>();
        auto u = a0Buf.Get<int32_t>();
        Gather(spare, data, imap[6 * 256], 0U, 256);
        int ping = 1;
        for (int stage = 6; stage >= 0; --stage) {
            LocalTensor<int32_t> cur = (ping == 0) ? data : spare;
            auto a = cur;
            auto b = cur[128];
            Add(t, a, b, 128);
            Sub(s, a, b, 128);
            Muls(t, t, kHalf, 128);
            Muls(s, s, kHalf, 128);
            PipeBarrier<PIPE_V>();
            for (int i = 0; i < 128; ++i) {
                int64_t xv = static_cast<int64_t>(t.GetValue(i)) % kQ;
                if (xv < 0) {
                    xv += kQ;
                }
                t.SetValue(i, static_cast<int32_t>(xv));
                xv = static_cast<int64_t>(s.GetValue(i)) % kQ;
                if (xv < 0) {
                    xv += kQ;
                }
                if (xv > kQ / 2) {
                    xv -= kQ;
                }
                s.SetValue(i, static_cast<int32_t>(xv));
            }
            Mul(s, s, irt[stage * 128], 128);
            Muls(u, s, -3327, 128);
            ShiftLeft(u, u, 16, 128);
            ShiftRight(u, u, 16, 128);
            Muls(u, u, 3329, 128);
            Sub(s, s, u, 128);
            ShiftRight(b, s, 16, 128);
            DataCopy(a, t, 128);
            if (stage > 0) {
                LocalTensor<int32_t> dst = (ping == 0) ? spare : data;
                Gather(dst, cur, imap[(stage - 1) * 256], 0U, 256);
                ping ^= 1;
            }
        }
        LocalTensor<int32_t> cur = (ping == 0) ? data : spare;
        PipeBarrier<PIPE_ALL>();
        BarrettCanonical(cur);
        if (ping != 0) {
            DataCopy(data, spare, 256);
            PipeBarrier<PIPE_ALL>();
        }
    }

    __aicore__ inline void BarrettCanonical(LocalTensor<int32_t> data)
    {
        auto t = tBuf.Get<int32_t>();
        auto s = sBuf.Get<int32_t>();
        PipeBarrier<PIPE_ALL>();
        Muls(s, data, 20159, 256);
        Adds(s, s, 1 << 25, 256);
        ShiftRight(s, s, 26, 256);
        Muls(s, s, 3329, 256);
        Sub(data, data, s, 256);
        ShiftRight(t, data, 31, 256);
        Muls(t, t, -3329, 256);
        Add(data, data, t, 256);
    }

    __aicore__ inline void BarrettRed128(LocalTensor<int32_t> data)
    {
        PipeBarrier<PIPE_V>();
        for (int i = 0; i < 128; ++i) {
            int64_t x = static_cast<int64_t>(data.GetValue(i));
            x %= kQ;
            if (x < 0) {
                x += kQ;
            }
            data.SetValue(i, static_cast<int32_t>(x));
        }
        PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline void BasemulAdd(LocalTensor<int32_t> acc, LocalTensor<int32_t> f,
                                      LocalTensor<int32_t> g, LocalTensor<int32_t> gamma,
                                      LocalTensor<uint32_t> ge, LocalTensor<uint32_t> go,
                                      LocalTensor<uint32_t> gp, LocalTensor<int32_t> spare)
    {
        auto a0 = a0Buf.Get<int32_t>();
        auto a1 = a1Buf.Get<int32_t>();
        auto b0 = b0Buf.Get<int32_t>();
        auto b1 = b1Buf.Get<int32_t>();
        auto h0 = h0Buf.Get<int32_t>();
        auto h1 = h1Buf.Get<int32_t>();
        Gather(a0, f, ge[0], 0U, 128);
        Gather(a1, f, go[0], 0U, 128);
        Gather(b0, g, ge[0], 0U, 128);
        Gather(b1, g, go[0], 0U, 128);
        Mul(h0, a0, b0, 128);
        BarrettRed128(h0);
        Mul(h1, a1, b1, 128);
        BarrettRed128(h1);
        Mul(h1, h1, gamma, 128);
        BarrettRed128(h1);
        Add(h0, h0, h1, 128);
        BarrettRed128(h0);
        Mul(h1, a0, b1, 128);
        BarrettRed128(h1);
        Mul(a0, a1, b0, 128);
        BarrettRed128(a0);
        Add(h1, h1, a0, 128);
        BarrettRed128(h1);
        DataCopy(spare, h0, 128);
        DataCopy(spare[128], h1, 128);
        Gather(f, spare, gp[0], 0U, 256);
        Add(acc, acc, f, 256);
    }

    TPipe pipe;
    TBuf<TPosition::VECCALC> dataBuf, packBuf, tBuf, sBuf;
    TBuf<TPosition::VECCALC> a0Buf, a1Buf, b0Buf, b1Buf, h0Buf, h1Buf;
    TBuf<TPosition::VECCALC> rootBuf, invRootBuf, mapBuf, invMapBuf, gammaBuf;
    TBuf<TPosition::VECCALC> evenMapBuf, oddMapBuf, packMapBuf, accBuf, tmpBuf;
    TBuf<TPosition::VECCALC> bytesBuf, msgBuf;
};

extern "C" __global__ __aicore__ void aiv_decrypt(
    GM_ADDR dkGm, GM_ADDR cGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm,
    GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR sHatGm, GM_ADDR uGm, GM_ADDR vGm, GM_ADDR uHatGm,
    GM_ADDR wHatGm, GM_ADDR wGm, GM_ADDR mGm)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);

    // 【注释补强 · 核入口分段】ML-KEM-512 PKE Decrypt（FIPS 203 Alg.15） · aiv-ntt
    // 单 launch 全链；中间态仅 GM/UB；k=2 η1=3。
    // 分段见 *_phase.hpp / Run() 内「——」条；禁 GATE/SoftSync/Host mid-sync。
    AivDecrypt kernel;
    kernel.Run(dkGm, cGm, rootsGm, mapGm, invRootsGm, invMapGm, gammaGm, sHatGm, uGm, vGm,
               uHatGm, wHatGm, wGm, mGm);
}
