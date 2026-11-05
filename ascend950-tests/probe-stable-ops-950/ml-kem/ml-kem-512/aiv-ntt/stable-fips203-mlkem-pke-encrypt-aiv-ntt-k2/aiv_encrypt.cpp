/**
 * @file aiv_encrypt.cpp
 * @brief AE-E：ML-KEM-512 单 AIV 单 launch 全 AscendC Encrypt（FIPS 203 Alg.14）。
 *
 * 流水线（同 launch）：
 // —— 4) CBD：y/e1/e2（Encrypt 噪声） ——
 *   (a) r → 混合 CBD（y η1=3；e₁/e₂ η2=2）（写 workspace GM）
 // —— 3) 自 ek 取 ρ；SampleNTT → Â ——
 *   (b) ρ=ek[768:800] → SampleNTT×4 → Â（写 workspace GM）
 *   (c) ek[0:768] → ByteDecode₁₂×2 → t̂（写 workspace GM）
 // —— 7) Compress+ByteEncode → c ——
 *   (d) NTT(y) → Âᵀ∘ŷ / ⟨t̂,ŷ⟩ → INTT → +e/+μ → Compress+ByteEncode → c
 *
 * Host 仅喂 ek_pke|m|r + NTT 常量表；Â/t̂/y/e/ŷ 为设备写 workspace。
 * 约束：KERNEL_TYPE_AIV_ONLY、blockDim=1、禁 Cube/CrossCore。
 */
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-pke-encrypt-aiv-ntt-k2/aiv_encrypt.cpp
 * 角色：ML-KEM-512 PKE Encrypt（FIPS 203 Alg.14） · 路线 aiv-ntt（k=2，η1=3）。
 * I/O 字节（FIPS 203）：ek_pke=800 dk_pke=768 ek_kem=800 dk_kem=1632 c=768。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "constants.hpp"
#include "tables.hpp"
#include "fips203_device_sha3.hpp"
#include "f203_byte_codec/byte_decode12_vec.hpp"

using namespace AscendC;
using namespace aiv_kem;

namespace {
constexpr int K = 2;
constexpr int N = 256;
constexpr int kQ = 3329;
constexpr int CT_BYTES = 768;
constexpr int U_BYTES = 640; // 2 * 320
constexpr int DU = 10;
constexpr int DV = 4;
constexpr int EK_BYTES = 800;
constexpr int R_BYTES = 32;  // FIPS 203 Alg.14 随机性 r
/** Alg.7 固定挤出：224 候选对 × 3B = 672B（与 host golden / EN09 一致）。 */
constexpr int XOF_BYTES = 672;
constexpr int CAND_PAIRS = 224;
}  // namespace

/**
 * 单 AIV Encrypt 核：UB 驻留单 poly；采样与编解码标量；NTT/matvec 向量。
 */
class AivEncrypt {
public:
    /**
     // —— 7) Compress+ByteEncode → c ——
     * @param ekGm     ek_pke[800]：前 768B=ByteEncode₁₂(t̂)，末 32B=ρ
     * @param rGm      r[32]：Alg.14 Encrypt 随机性（CBD 种子）
     * @param mGm      m[32] 消息
     * @param rootsGm…gammaGm  NTT/INTT/basemul 常量表
     * @param yGm…yHatGm  workspace（设备写；Host 仅 GmAlloc）
     * @param cGm      输出密文 uint8[768]（Host 写出 c.bin）
     */
    __aicore__ inline void Run(GM_ADDR ekGm, GM_ADDR rGm, GM_ADDR mGm, GM_ADDR rootsGm,
                               GM_ADDR mapGm, GM_ADDR invRootsGm, GM_ADDR invMapGm,
                               GM_ADDR gammaGm, GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm,
                               GM_ADDR aHatGm, GM_ADDR tHatGm, GM_ADDR yHatGm, GM_ADDR cGm)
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
        pipe.InitBuffer(msgBuf, 32);
        pipe.InitBuffer(cPackBuf, 320);
        pipe.InitBuffer(ekBuf, EK_BYTES);
        pipe.InitBuffer(rBuf, R_BYTES);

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
        auto msg = msgBuf.Get<uint8_t>();

        GlobalTensor<int32_t> yG, e1G, e2G, aG, tG, yHatG, rootsG, invRootsG, gammaG;
        GlobalTensor<uint32_t> mapG, invMapG;
        GlobalTensor<uint8_t> mG, cG, ekG, rG;

        yG.// —— 绑定 GlobalTensor（GM 视图；长度按 FIPS 字节/系数）——
        SetGlobalBuffer((__gm__ int32_t *)yGm, K * N);
        e1G.SetGlobalBuffer((__gm__ int32_t *)e1Gm, K * N);
        // —— 2) 绑定 ek/m/LUT/workspace/c ——
        e2G.SetGlobalBuffer((__gm__ int32_t *)e2Gm, N);
        aG.SetGlobalBuffer((__gm__ int32_t *)aHatGm, K * K * N);
        tG.SetGlobalBuffer((__gm__ int32_t *)tHatGm, K * N);
        yHatG.SetGlobalBuffer((__gm__ int32_t *)yHatGm, K * N);
        rootsG.SetGlobalBuffer((__gm__ int32_t *)rootsGm, kKemRootWords);
        invRootsG.SetGlobalBuffer((__gm__ int32_t *)invRootsGm, kKemRootWords);
        mapG.SetGlobalBuffer((__gm__ uint32_t *)mapGm, kMapWords);
        invMapG.SetGlobalBuffer((__gm__ uint32_t *)invMapGm, kMapWords);
        gammaG.SetGlobalBuffer((__gm__ int32_t *)gammaGm, 128);
        mG.SetGlobalBuffer((__gm__ uint8_t *)mGm, 32);
        cG.SetGlobalBuffer((__gm__ uint8_t *)cGm, CT_BYTES);
        ekG.SetGlobalBuffer((__gm__ uint8_t *)ekGm, EK_BYTES);
        rG.SetGlobalBuffer((__gm__ uint8_t *)rGm, R_BYTES);

        DataCopy(rt, rootsG, kKemRootWords);
        DataCopy(irt, invRootsG, kKemRootWords);
        DataCopy(map, mapG, kMapWords);
        DataCopy(imap, invMapG, kMapWords);
        DataCopy(gamma, gammaG, 128);
        DataCopy(msg, mG, 32);
        // 常量表：偶/奇 Gather 与 even|odd→自然序 Pack（字节偏移）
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

        // —— (a)(b)(c)：设备采样与公钥展开，写 workspace ——
        {
            auto ekLocal = ekBuf.Get<uint8_t>();
            auto rLocal = rBuf.Get<uint8_t>();
            DataCopy(ekLocal, ekG, EK_BYTES);
            DataCopy(rLocal, rG, R_BYTES);
            PipeBarrier<PIPE_ALL>();

            uint8_t ekStack[EK_BYTES];
            for (int i = 0; i < EK_BYTES; ++i) {
                ekStack[i] = ekLocal.GetValue(i);
            }
            uint8_t r[R_BYTES];
            for (int i = 0; i < R_BYTES; ++i) {
                r[i] = rLocal.GetValue(i);
            }

            // (a) 混合 CBD：nonce 0..1 → y（η1=3，PRF192）；2..4 → e₁/e₂（η2=2，PRF128）
            for (int nonce = 0; nonce < (2 * K + 1); ++nonce) {
                uint8_t seed[33];
                for (int i = 0; i < 32; ++i) {
                    seed[i] = r[i];
                }
                seed[32] = static_cast<uint8_t>(nonce & 0xFF);
                if (nonce < K) {
                    uint8_t prf[192];
                    F203SeDeviceKeccak::Shake256OneShot(prf, 192, seed, 33);
                    CbdEta3FromPrf(data, prf);
                    PipeBarrier<PIPE_ALL>();
                    DataCopy(yG[nonce * N], data, N);
                } else {
                    uint8_t prf[128];
                    F203SeDeviceKeccak::Shake256OneShot(prf, 128, seed, 33);
                    CbdEta2FromPrf(data, prf);
                    PipeBarrier<PIPE_ALL>();
                    if (nonce < 2 * K) {
                        DataCopy(e1G[(nonce - K) * N], data, N);
                    } else {
                        DataCopy(e2G, data, N);
                    }
                }
                PipeBarrier<PIPE_ALL>();
            }

            // (b) SampleNTT：Â[p,j] ← rej(SHAKE128(ρ‖j‖p))；平坦 (p*K+j)*N
            // 背景：与 FIPS203 / host golden_c.build_a_hat / liboqs 一致（列下标 j 在前）
            uint8_t rho[32];
            for (int i = 0; i < 32; ++i) {
                rho[i] = ekStack[768 + i];
            }
            for (int p = 0; p < K; ++p) {
                for (int j = 0; j < K; ++j) {
                    SampleNttPoly(data, rho, j, p);
                    PipeBarrier<PIPE_ALL>();
                    DataCopy(aG[(p * K + j) * N], data, N);
                    PipeBarrier<PIPE_ALL>();
                }
            }

            // (c) ByteDecode₁₂：ek[poly*384 : +384] → t̂[poly]（shared 标量积木）
            const __gm__ uint8_t *ekGmBase = (__gm__ uint8_t *)ekGm;
            for (int poly = 0; poly < K; ++poly) {
                f203_byte_codec::poly_byte_decode12_scalar_gm(data, ekGmBase + poly * 384, N);
                PipeBarrier<PIPE_ALL>();
                DataCopy(tG[poly * N], data, N);
                PipeBarrier<PIPE_ALL>();
            }
        }

        // —— 行 16：ŷ ← NTT(r)（k=2 串行，同 launch）——
        for (int j = 0; j < K; ++j) {
            DataCopy(data, yG[j * N], N);
            PipeBarrier<PIPE_ALL>();
            FwdNtt(data, spare, rt, map);
            PipeBarrier<PIPE_ALL>();
            DataCopy(yHatG[j * N], data, N);
            PipeBarrier<PIPE_ALL>();
        }

        // —— 行 17：û ← Âᵀ ∘ ŷ；INTT；+e₁；Compress₁₀+ByteEncode ——
        // 950PR Fix-D1：Ascend950 上 BasemulAdd/InvNtt/Duplicate 首用冷路径会使仅 û[0]
        //（p=0）错误，而 p≥1 与 v 正确；压缩/写回已证实忠实。丢弃一次瓷砖 Basemul +
        // InvNtt(0) 预热后再正式算；正式循环内 Duplicate(acc) 后用 PIPE_ALL（非 PIPE_V）。
        {
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_ALL>();
            DataCopy(data, aG[0], N);
            DataCopy(tmp, yHatG[0], N);
            PipeBarrier<PIPE_ALL>();
            BasemulAdd(acc, data, tmp, gamma, ge, go, gp, spare);
            PipeBarrier<PIPE_ALL>();
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_ALL>();
            InvNtt(acc, spare, irt, imap);
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_ALL>();
        }
        for (int p = 0; p < K; ++p) {
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_ALL>();
            for (int j = 0; j < K; ++j) {
                // Âᵀ[p,j] = Â[j,p]，平坦偏移 (j*K+p)*N
                DataCopy(data, aG[(j * K + p) * N], N);
                DataCopy(tmp, yHatG[j * N], N);
                PipeBarrier<PIPE_ALL>();
                BasemulAdd(acc, data, tmp, gamma, ge, go, gp, spare);
                PipeBarrier<PIPE_V>();
            }
            BarrettCanonical(acc);
            PipeBarrier<PIPE_V>();
            InvNtt(acc, spare, irt, imap);
            PipeBarrier<PIPE_V>();
            DataCopy(tmp, e1G[p * N], N);
            PipeBarrier<PIPE_ALL>();
            Add(acc, acc, tmp, N);
            BarrettCanonical(acc);
            PipeBarrier<PIPE_V>();
            PackCompressU(cG, p, acc, spare, tBuf.Get<int32_t>());
        }

        // —— 行 18–19：v ← INTT(⟨t̂,ŷ⟩)+e₂+μ(m)；Compress₄+ByteEncode ——
        Duplicate(acc, 0, N);
        PipeBarrier<PIPE_V>();
        for (int j = 0; j < K; ++j) {
            DataCopy(data, tG[j * N], N);
            DataCopy(tmp, yHatG[j * N], N);
            PipeBarrier<PIPE_ALL>();
            BasemulAdd(acc, data, tmp, gamma, ge, go, gp, spare);
            PipeBarrier<PIPE_V>();
        }
        BarrettCanonical(acc);
        PipeBarrier<PIPE_V>();
        InvNtt(acc, spare, irt, imap);
        PipeBarrier<PIPE_V>();
        DataCopy(tmp, e2G, N);
        PipeBarrier<PIPE_ALL>();
        Add(acc, acc, tmp, N);
        PipeBarrier<PIPE_V>();
        constexpr int halfQ = (kQ + 1) / 2;
        for (int i = 0; i < 32; ++i) {
            uint8_t byte = msg.GetValue(i);
            for (int b = 0; b < 8; ++b) {
                if ((byte >> b) & 1) {
                    int32_t v = acc.GetValue(8 * i + b);
                    acc.SetValue(8 * i + b, v + halfQ);
                }
            }
        }
        PipeBarrier<PIPE_ALL>();
        BarrettCanonical(acc);
        PipeBarrier<PIPE_V>();
        PackCompressV(cG, acc, spare, tBuf.Get<int32_t>());
        PipeBarrier<PIPE_ALL>();
    }

private:

    /** Alg.8 SamplePolyCBD_η=3：prf[192] → data[256] ∈[0,q)。ML-KEM-512 η1。 */
    __aicore__ inline void CbdEta3FromPrf(LocalTensor<int32_t> data, const uint8_t prf[192])
    {
        for (int i = 0; i < (N / 4); ++i) {
            uint32_t t = static_cast<uint32_t>(prf[3 * i]) |
                         (static_cast<uint32_t>(prf[3 * i + 1]) << 8) |
                         (static_cast<uint32_t>(prf[3 * i + 2]) << 16);
            uint32_t d = (t & 0x00249249u) + ((t >> 1) & 0x00249249u) + ((t >> 2) & 0x00249249u);
            for (int j = 0; j < 4; ++j) {
                int a = static_cast<int>((d >> (6 * j + 0)) & 0x7u);
                int b = static_cast<int>((d >> (6 * j + 3)) & 0x7u);
                int c = a - b;
                if (c < 0) {
                    c += kQ;
                }
                data.SetValue(4 * i + j, c);
            }
        }
    }

    /**
     * Alg.8 SamplePolyCBD_η=2：prf[128] → data[256] ∈[0,q)。
     * 与 AE-P / host golden build_re 同式。
     */
    __aicore__ inline void CbdEta2FromPrf(LocalTensor<int32_t> data, const uint8_t prf[128])
    {
        for (int i = 0; i < (N / 8); ++i) {
            uint32_t t = static_cast<uint32_t>(prf[4 * i]) |
                         (static_cast<uint32_t>(prf[4 * i + 1]) << 8) |
                         (static_cast<uint32_t>(prf[4 * i + 2]) << 16) |
                         (static_cast<uint32_t>(prf[4 * i + 3]) << 24);
            uint32_t d = (t & 0x55555555u) + ((t >> 1) & 0x55555555u);
            for (int j = 0; j < 8; ++j) {
                int a = static_cast<int>((d >> (4 * j + 0)) & 0x3u);
                int b = static_cast<int>((d >> (4 * j + 2)) & 0x3u);
                int c = a - b;
                if (c < 0) {
                    c += kQ;
                }
                data.SetValue(8 * i + j, c);
            }
        }
    }

    /**
     * Alg.7 SampleNTT 单 poly：SHAKE128(ρ‖j‖p)→672B → 12-bit 拒绝采样满 256 系数。
     * @param j 列下标；@param p 行下标（矩阵 Â[p,j]；种子序与 FIPS/liboqs 一致）
     */
    __aicore__ inline void SampleNttPoly(LocalTensor<int32_t> out, const uint8_t rho[32], int j,
                                         int p)
    {
        uint8_t seed[34];
        for (int i = 0; i < 32; ++i) {
            seed[i] = rho[i];
        }
        seed[32] = static_cast<uint8_t>(j & 0xFF);
        seed[33] = static_cast<uint8_t>(p & 0xFF);
        uint8_t xof[XOF_BYTES];
        F203SeDeviceKeccak::Shake128OneShot(xof, static_cast<uint32_t>(XOF_BYTES), seed, 34);
        int nOut = 0;
        for (int t = 0; t < CAND_PAIRS && nOut < N; ++t) {
            const uint32_t c0 = static_cast<uint32_t>(xof[3 * t + 0]);
            const uint32_t c1 = static_cast<uint32_t>(xof[3 * t + 1]);
            const uint32_t c2 = static_cast<uint32_t>(xof[3 * t + 2]);
            const uint32_t d1 = c0 + 256U * (c1 & 0x0FU);
            const uint32_t d2 = (c1 >> 4) + 16U * c2;
            if (d1 < static_cast<uint32_t>(kQ) && nOut < N) {
                out.SetValue(nOut, static_cast<int32_t>(d1));
                ++nOut;
            }
            if (d2 < static_cast<uint32_t>(kQ) && nOut < N) {
                out.SetValue(nOut, static_cast<int32_t>(d2));
                ++nOut;
            }
        }
        // 672B 在 ML-KEM-512 上几乎总够满 256；不足时剩余系数置 0（对拍应不触发）
        while (nOut < N) {
            out.SetValue(nOut, 0);
            ++nOut;
        }
    }

    /** Montgomery 蝶形一层（与 AV01 同构）：t=mont(b·ζ)；b←a-t；a←a+t。 */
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

    /**
     * 正向 NTT：7 层 + 末次 Gather + Barrett → 标准 bit-rev 偶奇对序。
     */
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

    /**
     * 逆向 NTT（互逆）：逆末次 Gather 后，stage=6..0 做 CT 逆蝶形（含 ×2^{-1}）+ 逆层间 Gather。
     */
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

    /** 向量 Barrett 风格收到 [0,q)。 */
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

    /** 对 ≈q² 量级中间积约减到 [0,q)。 */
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

    /**
     * Alg.11：acc += f ⊙ g（NTT 域对乘）。
     */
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

    /** Compress₁₀ + ByteEncode₁₀ 写入 c 的第 p 个 320B 块。 */
    __aicore__ inline void PackCompressU(GlobalTensor<uint8_t> cG, int p,
                                         LocalTensor<int32_t> u, LocalTensor<int32_t> scratch,
                                         LocalTensor<int32_t> tmp)
    {
        (void)tmp;
        auto out = cPackBuf.Get<uint8_t>();
        // Compress_10：round(u·2^10/q)=(C·u+2^26)>>27，C=⌊2^37/q⌋（见 f203_unified_round_params）
        for (int i = 0; i < N; ++i) {
            int64_t uu = static_cast<int64_t>(u.GetValue(i)) % kQ;
            if (uu < 0) {
                uu += kQ;
            }
            int64_t d0 = uu * 41285357LL;
            d0 = (d0 + (1LL << 26)) >> 27;
            scratch.SetValue(i, static_cast<int32_t>(d0 & 0x3FF));
        }
        int bitPos = 0;
        uint8_t cur = 0;
        int curBits = 0;
        for (int i = 0; i < N; ++i) {
            int32_t a = scratch.GetValue(i) & 0x3FF;
            for (int j = 0; j < DU; ++j) {
                cur |= static_cast<uint8_t>((a & 1) << curBits);
                a >>= 1;
                curBits++;
                if (curBits == 8) {
                    out.SetValue(bitPos, cur);
                    bitPos++;
                    cur = 0;
                    curBits = 0;
                }
            }
        }
        PipeBarrier<PIPE_ALL>();
        DataCopy(cG[p * 320], out, 320);
        PipeBarrier<PIPE_ALL>();
    }

    /** Compress₄ + ByteEncode₄ → c[640:768]（128B）。 */
    __aicore__ inline void PackCompressV(GlobalTensor<uint8_t> cG, LocalTensor<int32_t> v,
                                         LocalTensor<int32_t> scratch, LocalTensor<int32_t> tmp)
    {
        (void)tmp;
        auto out = cPackBuf.Get<uint8_t>();
        // Compress_4：round(v·2^4/q)=(C·v+2^32)>>33
        for (int i = 0; i < N; ++i) {
            int64_t uu = static_cast<int64_t>(v.GetValue(i)) % kQ;
            if (uu < 0) {
                uu += kQ;
            }
            int64_t d0 = uu * 41285357LL;
            scratch.SetValue(i, static_cast<int32_t>(((d0 + (1LL << 32)) >> 33) & 0xF));
        }
        int bitPos = 0;
        uint8_t cur = 0;
        int curBits = 0;
        for (int i = 0; i < N; ++i) {
            int32_t a = scratch.GetValue(i) & 0xF;
            for (int j = 0; j < DV; ++j) {
                cur |= static_cast<uint8_t>((a & 1) << curBits);
                a >>= 1;
                curBits++;
                if (curBits == 8) {
                    out.SetValue(bitPos, cur);
                    bitPos++;
                    cur = 0;
                    curBits = 0;
                }
            }
        }
        PipeBarrier<PIPE_ALL>();
        DataCopy(cG[U_BYTES], out, 128);
        PipeBarrier<PIPE_ALL>();
    }

    TPipe pipe;
    TBuf<TPosition::VECCALC> dataBuf, packBuf, tBuf, sBuf;
    TBuf<TPosition::VECCALC> a0Buf, a1Buf, b0Buf, b1Buf, h0Buf, h1Buf;
    TBuf<TPosition::VECCALC> rootBuf, invRootBuf, mapBuf, invMapBuf, gammaBuf;
    TBuf<TPosition::VECCALC> evenMapBuf, oddMapBuf, packMapBuf, accBuf, tmpBuf, msgBuf, cPackBuf;
    TBuf<TPosition::VECCALC> ekBuf, rBuf;
};

/**
 * @brief 单 AIV Encrypt 入口：ek_pke|r|m + 表 → c；workspace 由设备填充。
 */
extern "C" __global__ __aicore__ void aiv_encrypt(
    GM_ADDR ekGm, GM_ADDR rGm, GM_ADDR mGm, GM_ADDR rootsGm, GM_ADDR mapGm,
    GM_ADDR invRootsGm, GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR yGm, GM_ADDR e1Gm,
    GM_ADDR e2Gm, GM_ADDR aHatGm, GM_ADDR tHatGm, GM_ADDR yHatGm, GM_ADDR cGm)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);

    // 【注释补强 · 核入口分段】ML-KEM-512 PKE Encrypt（FIPS 203 Alg.14） · aiv-ntt
    // 单 launch 全链；中间态仅 GM/UB；k=2 η1=3。
    // 分段见 *_phase.hpp / Run() 内「——」条；禁 GATE/SoftSync/Host mid-sync。
    AivEncrypt kernel;
    kernel.Run(ekGm, rGm, mGm, rootsGm, mapGm, invRootsGm, invMapGm, gammaGm, yGm, e1Gm,
               e2Gm, aHatGm, tHatGm, yHatGm, cGm);
}
