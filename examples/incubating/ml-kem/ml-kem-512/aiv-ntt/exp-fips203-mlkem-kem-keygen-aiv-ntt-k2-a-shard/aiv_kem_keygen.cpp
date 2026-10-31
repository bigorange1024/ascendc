/**
 * @file aiv_kem_keygen.cpp
 * @brief AK-K：ML-KEM-512 单 AIV 单 launch 全 AscendC KEM.KeyGen（FIPS 203 Alg.16）。
 *
 * 流水线（同 launch）：
 *   (a) G(d‖k)=SHA3-512 → ρ‖σ
 *   (b) SampleNTT×4(ρ) → Â；CBD_η1=3(PRF(σ,N)) → s/e
 *   (c) ŝ←NTT(s)；ê←NTT(e)；t̂←Â∘ŝ+ê（NTT 域，非 Âᵀ）
 // —— 4) 拼 ek_kem；dk_kem←(dk_pke‖ek‖H(ek)‖z) ——
 *   (d) ek←ByteEncode₁₂(t̂)‖ρ；dk_pke←ByteEncode₁₂(ŝ)
 *   (e) dk_kem←dk_pke‖ek‖H(ek)‖z；ek_kem←ek
 *
 * Host 仅喂 d|z[64] + NTT 常量表；Â/s/e/ŝ/ê/t̂ 为设备写 workspace。
 * 约束：KERNEL_TYPE_AIV_ONLY、blockDim=1、禁 Cube/CrossCore。
 */
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k2/aiv_kem_keygen.cpp
 * 角色：ML-KEM-512 KEM KeyGen（FIPS 203 Alg.16） · 路线 aiv-ntt（k=2，η1=3）。
 * I/O 字节（FIPS 203）：ek_pke=800 dk_pke=768 ek_kem=800 dk_kem=1632 c=768。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"
#include "constants.hpp"
#include "tables.hpp"
#include "fips203_device_sha3.hpp"

using namespace AscendC;
using namespace aiv_kem;

namespace kem_shard {
constexpr uint32_t kPhaseFull = 0u;
constexpr uint32_t kPhasePrep = 1u;
constexpr uint32_t kPhaseAShard = 2u;
constexpr uint32_t kPhaseBody = 3u;
constexpr uint32_t kPhaseCbdShard = 4u;
constexpr uint32_t kMetaBytes = 128u;  // rho32|sigma32|z32|flag...
}

namespace {
constexpr int K = 2;
constexpr int N = 256;
constexpr int kQ = 3329;
constexpr int D_BYTES = 32;
constexpr int Z_BYTES = 32;
constexpr int DZ_BYTES = 64;
constexpr int EK_BYTES = 800;
constexpr int DK_PKE_BYTES = 768;
constexpr int DK_KEM_BYTES = 1632;  // dk_pke||ek||H||z
constexpr int POLY12_BYTES = 384;
constexpr int XOF_BYTES = 672;
constexpr int CAND_PAIRS = 224;
}  // namespace

/**
 * 单 AIV PKE.KeyGen 核：UB 驻留单 poly；采样标量；NTT/matvec 向量。
 */
class AivKemKeygen {
public:
    /**
     * @param dGm      随机性 d[32]
     * @param rootsGm…gammaGm  NTT/basemul 常量表
     * @param aHatGm…tHatGm   workspace（设备写）
     * @param ekGm     输出 ek_pke[800]
     * @param dkGm     输出 dk_pke[768]
     */
    __aicore__ inline void Run(GM_ADDR dzGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm,
                               GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR aHatGm, GM_ADDR sGm,
                               GM_ADDR eGm, GM_ADDR sHatGm, GM_ADDR eHatGm, GM_ADDR tHatGm,
                               GM_ADDR ekGm, GM_ADDR dkGm, GM_ADDR metaGm, uint32_t nCores,
                               uint32_t phase, int32_t bid)
    {
        // 【注释补强 · 2026-09-19 · aiv 分段】
        // 单 AIV / blockDim=1；禁 Cube/CrossCore；中间态仅 UB/GM workspace。
        // —— UB/Que 缓冲池初始化（单 poly / 表 / workspace；尺寸随 k 与算法变）——
        pipe.InitBuffer(dataBuf, 1024);
        pipe.InitBuffer(packBuf, 1024);
        pipe.InitBuffer(tBuf, 1024);
        // —— 1) UB/Que ——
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
        pipe.InitBuffer(encBuf, POLY12_BYTES);
        pipe.InitBuffer(dBuf, DZ_BYTES);
        pipe.InitBuffer(hBuf, 32);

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

        GlobalTensor<int32_t> aG, sG, eG, sHatG, eHatG, tHatG, rootsG, invRootsG, gammaG;
        GlobalTensor<uint32_t> mapG, invMapG;
        GlobalTensor<uint8_t> dzG, ekG, dkG;

        aG.// —— 绑定 GlobalTensor（GM 视图；长度按 FIPS 字节/系数）——
        SetGlobalBuffer((__gm__ int32_t *)aHatGm, K * K * N);
        sG.SetGlobalBuffer((__gm__ int32_t *)sGm, K * N);
        // —— 2) 绑定 dz / LUT / ek_kem|dk_kem ——
        eG.SetGlobalBuffer((__gm__ int32_t *)eGm, K * N);
        sHatG.SetGlobalBuffer((__gm__ int32_t *)sHatGm, K * N);
        eHatG.SetGlobalBuffer((__gm__ int32_t *)eHatGm, K * N);
        tHatG.SetGlobalBuffer((__gm__ int32_t *)tHatGm, K * N);
        rootsG.SetGlobalBuffer((__gm__ int32_t *)rootsGm, kKemRootWords);
        invRootsG.SetGlobalBuffer((__gm__ int32_t *)invRootsGm, kKemRootWords);
        mapG.SetGlobalBuffer((__gm__ uint32_t *)mapGm, kMapWords);
        invMapG.SetGlobalBuffer((__gm__ uint32_t *)invMapGm, kMapWords);
        gammaG.SetGlobalBuffer((__gm__ int32_t *)gammaGm, 128);
        dzG.SetGlobalBuffer((__gm__ uint8_t *)dzGm, DZ_BYTES);
        ekG.SetGlobalBuffer((__gm__ uint8_t *)ekGm, EK_BYTES);
        dkG.SetGlobalBuffer((__gm__ uint8_t *)dkGm, DK_KEM_BYTES);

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

        uint8_t rho[32];
        uint8_t sigma[32];
        uint8_t zStack[32];
        GlobalTensor<uint8_t> metaG;
        metaG.SetGlobalBuffer((__gm__ uint8_t *)metaGm, kem_shard::kMetaBytes);

        const bool doFull = (phase == kem_shard::kPhaseFull);
        const bool doPrep = doFull || (phase == kem_shard::kPhasePrep);
        const bool doA = doFull || (phase == kem_shard::kPhaseAShard);
        const bool doBody = doFull || (phase == kem_shard::kPhaseBody);

        if (doPrep) {
            if (!doFull && bid != 0) {
                return;
            }
            auto dzLocal = dBuf.Get<uint8_t>();
            DataCopy(dzLocal, dzG, DZ_BYTES);
            PipeBarrier<PIPE_ALL>();
            uint8_t dStack[33];
            for (int i = 0; i < D_BYTES; ++i) {
                dStack[i] = dzLocal.GetValue(i);
            }
            for (int i = 0; i < Z_BYTES; ++i) {
                zStack[i] = dzLocal.GetValue(D_BYTES + i);
            }
            dStack[32] = static_cast<uint8_t>(K & 0xFF);
            uint8_t gOut[64];
            F203SeDeviceKeccak::Sha3OneShot(gOut, 64, dStack, 33);
            for (int i = 0; i < 32; ++i) {
                rho[i] = gOut[i];
                sigma[i] = gOut[32 + i];
            }
            if (!doFull) {
                auto mloc = hBuf.Get<uint8_t>();
                for (int i = 0; i < 32; ++i) mloc.SetValue(i, rho[i]);
                PipeBarrier<PIPE_ALL>();
                DataCopy(metaG[0], mloc, 32);
                PipeBarrier<PIPE_ALL>();
                for (int i = 0; i < 32; ++i) mloc.SetValue(i, sigma[i]);
                PipeBarrier<PIPE_ALL>();
                DataCopy(metaG[32], mloc, 32);
                PipeBarrier<PIPE_ALL>();
                for (int i = 0; i < 32; ++i) mloc.SetValue(i, zStack[i]);
                PipeBarrier<PIPE_ALL>();
                DataCopy(metaG[64], mloc, 32);
                PipeBarrier<PIPE_ALL>();
                for (int i = 0; i < 32; ++i) mloc.SetValue(i, 0);
                PipeBarrier<PIPE_ALL>();
                DataCopy(metaG[96], mloc, 32);
                PipeBarrier<PIPE_ALL>();
                return;
            }
        } else if (doA || doBody || phase == kem_shard::kPhaseCbdShard) {
            auto mloc = hBuf.Get<uint8_t>();
            DataCopy(mloc, metaG[0], 32);
            PipeBarrier<PIPE_ALL>();
            for (int i = 0; i < 32; ++i) rho[i] = mloc.GetValue(i);
            DataCopy(mloc, metaG[32], 32);
            PipeBarrier<PIPE_ALL>();
            for (int i = 0; i < 32; ++i) sigma[i] = mloc.GetValue(i);
            DataCopy(mloc, metaG[64], 32);
            PipeBarrier<PIPE_ALL>();
            for (int i = 0; i < 32; ++i) zStack[i] = mloc.GetValue(i);
        }

        if (doA) {
            const uint32_t cores = doFull ? 1u : (nCores == 0u ? 1u : nCores);
            for (int p = 0; p < K; ++p) {
                for (int j = 0; j < K; ++j) {
                    const uint32_t t = static_cast<uint32_t>(p * K + j);
                    if (!doFull && (t % cores) != static_cast<uint32_t>(bid)) {
                        continue;
                    }
                    SampleNttPoly(data, rho, j, p);
                    PipeBarrier<PIPE_ALL>();
                    DataCopy(aG[(p * K + j) * N], data, N);
                    PipeBarrier<PIPE_ALL>();
                }
            }
            if (!doFull) {
                return;
            }
        }

        if (!doBody) {
            return;
        }
        if (!doFull && bid != 0) {
            return;
        }

        // CBD：Full/Body 默认串行；CbdShard 按 nonce%nCores==bid；Body 若 meta[95]==0xCB 则跳过
        bool skipCbdInBody = false;
        if (phase == kem_shard::kPhaseBody) {
            auto mflag = hBuf.Get<uint8_t>();
            DataCopy(mflag, metaG[96], 32);
            PipeBarrier<PIPE_ALL>();
            skipCbdInBody = (mflag.GetValue(0) == static_cast<uint8_t>(0xCB));
        }
        if ((phase == kem_shard::kPhaseCbdShard) || (doFull) || (doBody && !skipCbdInBody)) {
            if (phase == kem_shard::kPhaseCbdShard && bid < 0) {
                return;
            }
            if (phase == kem_shard::kPhaseBody && bid != 0) {
                // already gated above for Body
            }
            const bool shardCbd = (phase == kem_shard::kPhaseCbdShard);
            const uint32_t cores = shardCbd ? (nCores == 0u ? 1u : nCores) : 1u;
            for (int nonce = 0; nonce < 2 * K; ++nonce) {
                if (shardCbd && (static_cast<uint32_t>(nonce) % cores) != static_cast<uint32_t>(bid)) {
                    continue;
                }
                uint8_t seed[33];
                for (int i = 0; i < 32; ++i) {
                    seed[i] = sigma[i];
                }
                seed[32] = static_cast<uint8_t>(nonce & 0xFF);
            uint8_t prf[192];
            F203SeDeviceKeccak::Shake256OneShot(prf, 192, seed, 33);
            CbdEta3FromPrf(data, prf);
                PipeBarrier<PIPE_ALL>();
                if (nonce < K) {
                    DataCopy(sG[nonce * N], data, N);
                } else {
                    DataCopy(eG[(nonce - K) * N], data, N);
                }
                PipeBarrier<PIPE_ALL>();
            }
            if (shardCbd) {
                // 标记 CBD 已由分片完成，供 Body 跳过
                if (bid == 0) {
                    auto mloc = hBuf.Get<uint8_t>();
                    for (int i = 0; i < 32; ++i) mloc.SetValue(i, 0);
                    mloc.SetValue(0, static_cast<uint8_t>(0xCB));  // meta[96]
                    PipeBarrier<PIPE_ALL>();
                    DataCopy(metaG[96], mloc, 32);
                    PipeBarrier<PIPE_ALL>();
                }
                return;
            }
        }

        // —— (c) ŝ←NTT(s)；ê←NTT(e) ——
        for (int i = 0; i < K; ++i) {
            DataCopy(data, sG[i * N], N);
            PipeBarrier<PIPE_ALL>();
            FwdNtt(data, spare, rt, map);
            PipeBarrier<PIPE_ALL>();
            DataCopy(sHatG[i * N], data, N);
            PipeBarrier<PIPE_ALL>();
        }
        for (int i = 0; i < K; ++i) {
            DataCopy(data, eG[i * N], N);
            PipeBarrier<PIPE_ALL>();
            FwdNtt(data, spare, rt, map);
            PipeBarrier<PIPE_ALL>();
            DataCopy(eHatG[i * N], data, N);
            PipeBarrier<PIPE_ALL>();
        }

        // —— t̂ ← Â ∘ ŝ + ê（行 p：Σ_j Â[p,j]⊙ŝ[j]）——
        for (int p = 0; p < K; ++p) {
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_V>();
            for (int j = 0; j < K; ++j) {
                DataCopy(data, aG[(p * K + j) * N], N);
                DataCopy(tmp, sHatG[j * N], N);
                PipeBarrier<PIPE_ALL>();
                BasemulAdd(acc, data, tmp, gamma, ge, go, gp, spare);
                PipeBarrier<PIPE_V>();
            }
            BarrettCanonical(acc);
            PipeBarrier<PIPE_V>();
            DataCopy(tmp, eHatG[p * N], N);
            PipeBarrier<PIPE_ALL>();
            Add(acc, acc, tmp, N);
            BarrettCanonical(acc);
            PipeBarrier<PIPE_V>();
            DataCopy(tHatG[p * N], acc, N);
            PipeBarrier<PIPE_ALL>();
            // ek 前 768B：ByteEncode₁₂(t̂[p])
            ByteEncode12(ekG, p * POLY12_BYTES, acc);
        }
        // ek 末 32B = ρ
        {
            auto enc = encBuf.Get<uint8_t>();
            for (int i = 0; i < 32; ++i) {
                enc.SetValue(i, rho[i]);
            }
            PipeBarrier<PIPE_ALL>();
            DataCopy(ekG[K * POLY12_BYTES], enc, 32);
            PipeBarrier<PIPE_ALL>();
        }
        // dk_pke ← ByteEncode₁₂(ŝ) 写入 dk_kem[0:768]
        for (int i = 0; i < K; ++i) {
            DataCopy(data, sHatG[i * N], N);
            PipeBarrier<PIPE_ALL>();
            ByteEncode12(dkG, i * POLY12_BYTES, data);
        }
        // —— Alg.16 尾：dk_kem ← dk_pke‖ek‖H(ek)‖z ——
        {
            // 拷 ek → dk[768:1568]
            auto enc = encBuf.Get<uint8_t>();
            for (int off = 0; off < EK_BYTES; off += POLY12_BYTES) {
                int n = POLY12_BYTES;
                if (off + n > EK_BYTES) {
                    n = EK_BYTES - off;
                }
                DataCopy(enc, ekG[off], n);
                PipeBarrier<PIPE_ALL>();
                DataCopy(dkG[DK_PKE_BYTES + off], enc, n);
                PipeBarrier<PIPE_ALL>();
            }
            // H(ek)=SHA3-256
            uint8_t ekStack[EK_BYTES];
            for (int off = 0; off < EK_BYTES; off += POLY12_BYTES) {
                int n = POLY12_BYTES;
                if (off + n > EK_BYTES) {
                    n = EK_BYTES - off;
                }
                DataCopy(enc, ekG[off], n);
                PipeBarrier<PIPE_ALL>();
                for (int i = 0; i < n; ++i) {
                    ekStack[off + i] = enc.GetValue(i);
                }
            }
            uint8_t hStack[32];
            F203SeDeviceKeccak::Sha3OneShot(hStack, 32, ekStack, static_cast<uint32_t>(EK_BYTES));
            auto hLocal = hBuf.Get<uint8_t>();
            for (int i = 0; i < 32; ++i) {
                hLocal.SetValue(i, hStack[i]);
            }
            PipeBarrier<PIPE_ALL>();
            DataCopy(dkG[DK_PKE_BYTES + EK_BYTES], hLocal, 32);
            PipeBarrier<PIPE_ALL>();
            for (int i = 0; i < 32; ++i) {
                hLocal.SetValue(i, zStack[i]);
            }
            PipeBarrier<PIPE_ALL>();
            DataCopy(dkG[DK_PKE_BYTES + EK_BYTES + 32], hLocal, 32);
            PipeBarrier<PIPE_ALL>();
        }
        (void)irt;
        (void)imap;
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

    /** Alg.8 SamplePolyCBD_η=2：prf[128] → data[256] ∈[0,q)。 */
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
        while (nOut < N) {
            out.SetValue(nOut, 0);
            ++nOut;
        }
    }

    /** Montgomery 蝶形一层（与 AE-E/AV01 同构）。 */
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

    /** 正向 NTT：7 层 + 末次 Gather + Barrett。 */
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

    /** Alg.11：acc += f ⊙ g（NTT 域对乘）。 */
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

    /**
     * ByteEncode₁₂：256 个 12-bit 系数 → 384B，写入 ek/dk 的 offset 起。
     * 背景：Alg.5；每 2 系数挤 3 字节（与 host golden / liboqs 一致）。
     */
    __aicore__ inline void ByteEncode12(GlobalTensor<uint8_t> outG, int byteOff,
                                        LocalTensor<int32_t> coeffs)
    {
        auto enc = encBuf.Get<uint8_t>();
        for (int i = 0; i < N / 2; ++i) {
            int32_t t0 = coeffs.GetValue(2 * i) % kQ;
            if (t0 < 0) {
                t0 += kQ;
            }
            int32_t t1 = coeffs.GetValue(2 * i + 1) % kQ;
            if (t1 < 0) {
                t1 += kQ;
            }
            t0 &= 0xFFF;
            t1 &= 0xFFF;
            enc.SetValue(3 * i + 0, static_cast<uint8_t>(t0 & 0xFF));
            enc.SetValue(3 * i + 1, static_cast<uint8_t>(((t0 >> 8) & 0x0F) | ((t1 & 0x0F) << 4)));
            enc.SetValue(3 * i + 2, static_cast<uint8_t>((t1 >> 4) & 0xFF));
        }
        PipeBarrier<PIPE_ALL>();
        DataCopy(outG[byteOff], enc, POLY12_BYTES);
        PipeBarrier<PIPE_ALL>();
    }

    TPipe pipe;
    TBuf<TPosition::VECCALC> dataBuf, packBuf, tBuf, sBuf;
    TBuf<TPosition::VECCALC> a0Buf, a1Buf, b0Buf, b1Buf, h0Buf, h1Buf;
    TBuf<TPosition::VECCALC> rootBuf, invRootBuf, mapBuf, invMapBuf, gammaBuf;
    TBuf<TPosition::VECCALC> evenMapBuf, oddMapBuf, packMapBuf, accBuf, tmpBuf;
    TBuf<TPosition::VECCALC> encBuf, dBuf, hBuf;
};

/**
 * @brief 单 AIV PKE.KeyGen 入口：d + 表 → ek_pke|dk_pke；workspace 由设备填充。
 */
/**
 * T23 多实例：blockDim=N；AIV[bid] = 第 bid 份 ML-KEM-512 KeyGen。
 */
extern "C" __global__ __aicore__ void aiv_kem_keygen(
    GM_ADDR dzGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm, GM_ADDR invMapGm,
    GM_ADDR gammaGm, GM_ADDR aHatGm, GM_ADDR sGm, GM_ADDR eGm, GM_ADDR sHatGm, GM_ADDR eHatGm,
    GM_ADDR tHatGm, GM_ADDR ekGm, GM_ADDR dkGm, GM_ADDR metaGm, uint32_t nCores, uint32_t phase)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);

    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    const uint32_t nInst = (phase == kem_shard::kPhaseFull) ? nCores : 1u;
    if (phase == kem_shard::kPhaseFull) {
        if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) {
            return;
        }
        const uint32_t u = static_cast<uint32_t>(bid);
        GM_ADDR dzI = dzGm + u * DZ_BYTES;
        GM_ADDR aHatI = aHatGm + u * (K * K * N * 4);
        GM_ADDR sI = sGm + u * (K * N * 4);
        GM_ADDR eI = eGm + u * (K * N * 4);
        GM_ADDR sHatI = sHatGm + u * (K * N * 4);
        GM_ADDR eHatI = eHatGm + u * (K * N * 4);
        GM_ADDR tHatI = tHatGm + u * (K * N * 4);
        GM_ADDR ekI = ekGm + u * EK_BYTES;
        GM_ADDR dkI = dkGm + u * DK_KEM_BYTES;
        GM_ADDR metaI = metaGm + u * kem_shard::kMetaBytes;
        AivKemKeygen kernel;
        kernel.Run(dzI, rootsGm, mapGm, invRootsGm, invMapGm, gammaGm, aHatI, sI, eI, sHatI, eHatI,
                   tHatI, ekI, dkI, metaI, nCores, phase, bid);
        return;
    }
    if (bid < 0 || static_cast<uint32_t>(bid) >= nCores) {
        return;
    }
    AivKemKeygen kernel;
    kernel.Run(dzGm, rootsGm, mapGm, invRootsGm, invMapGm, gammaGm, aHatGm, sGm, eGm, sHatGm, eHatGm,
               tHatGm, ekGm, dkGm, metaGm, nCores, phase, bid);
}
