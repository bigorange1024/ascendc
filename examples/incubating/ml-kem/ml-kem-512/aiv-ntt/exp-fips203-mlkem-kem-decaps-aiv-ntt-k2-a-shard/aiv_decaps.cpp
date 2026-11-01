/**
 * @file aiv_decaps.cpp
 * @brief AD-P：ML-KEM-512 Decaps · 可选 Prep→AShard→Body SampleNTT 分片（FIPS 203 Alg.18）。
 *
 * 流水线（同 launch）：
 *   (1) Decrypt(dk_pke,c) → m′
 // —— 5) 重加密路径（与 Encaps 对称） ——
 *   (2) G(m′‖h) → K′‖r；Encrypt(ek,m′,r) → c′
 *   (3) J(z‖c)；cmov(K′,K̄,c≠c′) → K
 *
 * Host 仅喂 dk_kem|c + NTT 表。禁 Cube/CrossCore。
 */
/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k2/aiv_decaps.cpp
 * 角色：ML-KEM-512 KEM Decaps（FIPS 203 Alg.18） · 路线 aiv-ntt（k=2，η1=3）。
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

namespace kem_shard {
constexpr uint32_t kPhaseFull = 0u;
constexpr uint32_t kPhasePrep = 1u;
constexpr uint32_t kPhaseAShard = 2u;
constexpr uint32_t kPhaseBody = 3u;
constexpr uint32_t kMetaBytes = 64u;
}

namespace {
constexpr int K = 2;
constexpr int N = 256;
constexpr int kQ = 3329;
constexpr int DK_KEM_BYTES = 1632;
constexpr int DK_PKE_BYTES = 768;
constexpr int EK_BYTES = 800;
constexpr int CT_BYTES = 768;
constexpr int U_BYTES = 640;
constexpr int V_BYTES = 128;
constexpr int POLY_DU_BYTES = 320; // du=10 → 10*256/8
constexpr int DU = 10;
constexpr int DV = 4;
constexpr int M_BYTES = 32;
constexpr int K_BYTES = 32;
constexpr int XOF_BYTES = 672;
constexpr int CAND_PAIRS = 224;
}  // namespace

class AivDecaps {
public:
    /**
     * @param dkKemGm dk_kem[1632]=dk_pke‖ek‖h‖z
     * @param cGm     输入密文 c[768]
     * @param …LUT…   NTT/INTT/basemul 表
     * @param …ws…    decrypt+encrypt workspace
     * @param cPrimeGm 设备写 c′（比对用）
     * @param kGm     输出 K[32]
     */
    __aicore__ inline void Run(
        GM_ADDR dkKemGm, GM_ADDR cGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm,
        GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR sHatGm, GM_ADDR uGm, GM_ADDR vGm,
        GM_ADDR uHatGm, GM_ADDR wHatGm, GM_ADDR wGm, GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm,
        GM_ADDR aHatGm, GM_ADDR tHatGm, GM_ADDR yHatGm, GM_ADDR cPrimeGm, GM_ADDR kGm,
        GM_ADDR metaGm, uint32_t nCores, uint32_t phase, int32_t bid)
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
        pipe.InitBuffer(msgBuf, 32);
        pipe.InitBuffer(cPackBuf, 320);
        pipe.InitBuffer(bytesBuf, POLY_DU_BYTES);
        pipe.InitBuffer(ekBuf, EK_BYTES);
        pipe.InitBuffer(kOutBuf, 64);
        pipe.InitBuffer(cCmpBuf, POLY_DU_BYTES);  // CT 分块比对缓冲（du=10 → 320B）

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

        GlobalTensor<int32_t> sG, uG, vG, uHatG, wHatG, wG;
        GlobalTensor<int32_t> yG, e1G, e2G, aG, tG, yHatG, rootsG, invRootsG, gammaG;
        GlobalTensor<uint32_t> mapG, invMapG;
        GlobalTensor<uint8_t> dkG, cG, cPrimeG, kG;

        sG.// —— 绑定 GlobalTensor（GM 视图；长度按 FIPS 字节/系数）——
        SetGlobalBuffer((__gm__ int32_t *)sHatGm, K * N);
        uG.SetGlobalBuffer((__gm__ int32_t *)uGm, K * N);
        // —— 2) 绑定 dk_kem/c / K ——
        vG.SetGlobalBuffer((__gm__ int32_t *)vGm, N);
        uHatG.SetGlobalBuffer((__gm__ int32_t *)uHatGm, K * N);
        wHatG.SetGlobalBuffer((__gm__ int32_t *)wHatGm, N);
        wG.SetGlobalBuffer((__gm__ int32_t *)wGm, N);
        yG.SetGlobalBuffer((__gm__ int32_t *)yGm, K * N);
        e1G.SetGlobalBuffer((__gm__ int32_t *)e1Gm, K * N);
        e2G.SetGlobalBuffer((__gm__ int32_t *)e2Gm, N);
        aG.SetGlobalBuffer((__gm__ int32_t *)aHatGm, K * K * N);
        tG.SetGlobalBuffer((__gm__ int32_t *)tHatGm, K * N);
        yHatG.SetGlobalBuffer((__gm__ int32_t *)yHatGm, K * N);
        rootsG.SetGlobalBuffer((__gm__ int32_t *)rootsGm, kKemRootWords);
        invRootsG.SetGlobalBuffer((__gm__ int32_t *)invRootsGm, kKemRootWords);
        mapG.SetGlobalBuffer((__gm__ uint32_t *)mapGm, kMapWords);
        invMapG.SetGlobalBuffer((__gm__ uint32_t *)invMapGm, kMapWords);
        gammaG.SetGlobalBuffer((__gm__ int32_t *)gammaGm, 128);
        dkG.SetGlobalBuffer((__gm__ uint8_t *)dkKemGm, DK_KEM_BYTES);
        cG.SetGlobalBuffer((__gm__ uint8_t *)cGm, CT_BYTES);
        cPrimeG.SetGlobalBuffer((__gm__ uint8_t *)cPrimeGm, CT_BYTES);
        kG.SetGlobalBuffer((__gm__ uint8_t *)kGm, K_BYTES);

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


        GlobalTensor<uint8_t> metaG;
        metaG.SetGlobalBuffer((__gm__ uint8_t *)metaGm, kem_shard::kMetaBytes);
        const bool doFull = (phase == kem_shard::kPhaseFull);
        const bool skipSample = (phase == kem_shard::kPhaseBody);
        uint8_t rho[32];

        if (phase == kem_shard::kPhasePrep) {
            if (bid != 0) return;
            auto mloc = msgBuf.Get<uint8_t>();
            // ρ = ek[K*384:] ⊂ dk_kem[DK_PKE + K*384 :]
            DataCopy(mloc, dkG[DK_PKE_BYTES + K * 384], 32);
            PipeBarrier<PIPE_ALL>();
            DataCopy(metaG[0], mloc, 32);
            PipeBarrier<PIPE_ALL>();
            return;
        }
        if (phase == kem_shard::kPhaseAShard) {
            auto mloc = msgBuf.Get<uint8_t>();
            DataCopy(mloc, metaG[0], 32);
            PipeBarrier<PIPE_ALL>();
            for (int i = 0; i < 32; ++i) rho[i] = mloc.GetValue(i);
            const uint32_t cores = nCores == 0u ? 1u : nCores;
            for (int p = 0; p < K; ++p) {
                for (int j = 0; j < K; ++j) {
                    if ((static_cast<uint32_t>(p * K + j) % cores) != static_cast<uint32_t>(bid)) continue;
                    SampleNttPoly(data, rho, j, p);
                    PipeBarrier<PIPE_ALL>();
                    DataCopy(aG[(p * K + j) * N], data, N);
                    PipeBarrier<PIPE_ALL>();
                }
            }
            return;
        }
        if (!(doFull || phase == kem_shard::kPhaseBody)) return;
        if (!doFull && bid != 0) return;

        // 解析 dk_kem：dk_pke | ek | h | z
        uint8_t hStack[32];
        uint8_t zStack[32];
        uint8_t ekStack[EK_BYTES];
        {
            auto ekLocal = ekBuf.Get<uint8_t>();
            // h/z 在尾 64B
            DataCopy(ekLocal, dkG[DK_PKE_BYTES + EK_BYTES], 64);
            PipeBarrier<PIPE_ALL>();
            for (int i = 0; i < 32; ++i) {
                hStack[i] = ekLocal.GetValue(i);
                zStack[i] = ekLocal.GetValue(32 + i);
            }
            // ek 分段拷入栈（384×4 + 32）
            for (int off = 0; off < EK_BYTES; off += 384) {
                int n = 384;
                if (off + n > EK_BYTES) n = EK_BYTES - off;
                DataCopy(ekLocal, dkG[DK_PKE_BYTES + off], n);
                PipeBarrier<PIPE_ALL>();
                for (int i = 0; i < n; ++i) ekStack[off + i] = ekLocal.GetValue(i);
            }
        }

        // ========== (1) Alg.15 Decrypt → m′ ==========
        {
            const __gm__ uint8_t *dkBase = (__gm__ uint8_t *)dkKemGm;
            for (int p = 0; p < K; ++p) {
                f203_byte_codec::poly_byte_decode12_scalar_gm(data, dkBase + p * 384, N);
                PipeBarrier<PIPE_ALL>();
                DataCopy(sG[p * N], data, N);
                PipeBarrier<PIPE_ALL>();
            }
            auto bytes = bytesBuf.Get<uint8_t>();
            for (int p = 0; p < K; ++p) {
                DataCopy(bytes, cG[p * POLY_DU_BYTES], POLY_DU_BYTES);
                PipeBarrier<PIPE_ALL>();
                // —— 3) 拆 dk；Decrypt → m' ——
                ByteDecodeD(data, bytes, DU);
                for (int i = 0; i < N; ++i) data.SetValue(i, DecompressD(data.GetValue(i), DU));
                PipeBarrier<PIPE_ALL>();
                DataCopy(uG[p * N], data, N);
                PipeBarrier<PIPE_ALL>();
            }
            DataCopy(bytes, cG[U_BYTES], V_BYTES);
            PipeBarrier<PIPE_ALL>();
            ByteDecodeD(data, bytes, DV);
            for (int i = 0; i < N; ++i) data.SetValue(i, DecompressD(data.GetValue(i), DV));
            PipeBarrier<PIPE_ALL>();
            DataCopy(vG, data, N);
            PipeBarrier<PIPE_ALL>();

            for (int j = 0; j < K; ++j) {
                DataCopy(data, uG[j * N], N);
                PipeBarrier<PIPE_ALL>();
                FwdNtt(data, spare, rt, map);
                PipeBarrier<PIPE_ALL>();
                DataCopy(uHatG[j * N], data, N);
                PipeBarrier<PIPE_ALL>();
            }
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_V>();
            for (int j = 0; j < K; ++j) {
                DataCopy(data, sG[j * N], N);
                DataCopy(tmp, uHatG[j * N], N);
                PipeBarrier<PIPE_ALL>();
                BasemulAdd(acc, data, tmp, gamma, ge, go, gp, spare);
                PipeBarrier<PIPE_V>();
            }
            BarrettCanonical(acc);
            PipeBarrier<PIPE_V>();
            InvNtt(acc, spare, irt, imap);
            PipeBarrier<PIPE_V>();
            DataCopy(tmp, vG, N);
            PipeBarrier<PIPE_ALL>();
            for (int i = 0; i < M_BYTES; ++i) msg.SetValue(i, 0);
            for (int i = 0; i < N; ++i) {
                int64_t diff = static_cast<int64_t>(tmp.GetValue(i)) - static_cast<int64_t>(acc.GetValue(i));
                diff %= kQ;
                if (diff < 0) diff += kQ;
                if (Compress1(static_cast<int32_t>(diff))) {
                    uint8_t b = msg.GetValue(i >> 3);
                    msg.SetValue(i >> 3, static_cast<uint8_t>(b | (1u << (i & 7))));
                }
            }
            PipeBarrier<PIPE_ALL>();
        }

        // ========== (2) G(m′‖h) → K′‖r；Encrypt → c′ ==========
        uint8_t kPrime[32];
        {
            uint8_t mh[64];
            for (int i = 0; i < 32; ++i) {
                mh[i] = msg.GetValue(i);
                mh[32 + i] = hStack[i];
            }
            uint8_t gOut[64];
            // —— 4) FO 重封装比较；accept/reject 选 K ——
            F203SeDeviceKeccak::Sha3OneShot(gOut, 64, mh, 64);
            for (int i = 0; i < 32; ++i) kPrime[i] = gOut[i];
            uint8_t coins[32];
            for (int i = 0; i < 32; ++i) coins[i] = gOut[32 + i];

            // 混合 CBD：y←η1=3（192B）；e₁/e₂←η2=2（128B）
            for (int nonce = 0; nonce < (2 * K + 1); ++nonce) {
                uint8_t seed[33];
                for (int i = 0; i < 32; ++i) seed[i] = coins[i];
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
                    if (nonce < 2 * K) DataCopy(e1G[(nonce - K) * N], data, N);
                    else DataCopy(e2G, data, N);
                }
                PipeBarrier<PIPE_ALL>();
            }
            // —— SampleNTT（Body 跳过；AShard 已写 Â）——
            if (!skipSample) {
                for (int i = 0; i < 32; ++i) rho[i] = ekStack[K * 384 + i];
                for (int p = 0; p < K; ++p) {
                    for (int j = 0; j < K; ++j) {
                        SampleNttPoly(data, rho, j, p);
                        PipeBarrier<PIPE_ALL>();
                        DataCopy(aG[(p * K + j) * N], data, N);
                        PipeBarrier<PIPE_ALL>();
                    }
                }
            }
            // ByteDecode12 t̂ from ek
            for (int poly = 0; poly < K; ++poly) {
                // 用栈中 ek 写临时：经 GM 指针不可用栈；改为标量填 data
                // 直接从 ekStack 解码（避免二次 GM）
                const uint8_t *row = ekStack + poly * 384;
                for (int i = 0; i < N / 2; ++i) {
                    uint32_t b0 = row[3 * i + 0];
                    uint32_t b1 = row[3 * i + 1];
                    uint32_t b2 = row[3 * i + 2];
                    data.SetValue(2 * i, static_cast<int32_t>(b0 | ((b1 & 0x0Fu) << 8)));
                    data.SetValue(2 * i + 1, static_cast<int32_t>((b1 >> 4) | (b2 << 4)));
                }
                PipeBarrier<PIPE_ALL>();
                DataCopy(tG[poly * N], data, N);
                PipeBarrier<PIPE_ALL>();
            }
        }

        // Encrypt body → cPrimeG（同 AE-E）
        for (int j = 0; j < K; ++j) {
            DataCopy(data, yG[j * N], N);
            PipeBarrier<PIPE_ALL>();
            FwdNtt(data, spare, rt, map);
            PipeBarrier<PIPE_ALL>();
            DataCopy(yHatG[j * N], data, N);
            PipeBarrier<PIPE_ALL>();
        }
        for (int p = 0; p < K; ++p) {
            Duplicate(acc, 0, N);
            PipeBarrier<PIPE_V>();
            for (int j = 0; j < K; ++j) {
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
            PackCompressU(cPrimeG, p, acc, spare, tBuf.Get<int32_t>());
        }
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
                    int32_t vv = acc.GetValue(8 * i + b);
                    acc.SetValue(8 * i + b, vv + halfQ);
                }
            }
        }
        PipeBarrier<PIPE_ALL>();
        BarrettCanonical(acc);
        PipeBarrier<PIPE_V>();
        PackCompressV(cPrimeG, acc, spare, tBuf.Get<int32_t>());
        PipeBarrier<PIPE_ALL>();

        // ========== (3) 比对 c vs c′；J(z‖c)；cmov → K ==========
        {
            uint8_t fail = 0;
            auto blk = cCmpBuf.Get<uint8_t>();
            for (int off = 0; off < CT_BYTES; off += POLY_DU_BYTES) {
                int n = POLY_DU_BYTES;
                if (off + n > CT_BYTES) n = CT_BYTES - off;
                DataCopy(blk, cG[off], n);
                PipeBarrier<PIPE_ALL>();
                uint8_t a[POLY_DU_BYTES];
                for (int i = 0; i < n; ++i) a[i] = blk.GetValue(i);
                DataCopy(blk, cPrimeG[off], n);
                PipeBarrier<PIPE_ALL>();
                for (int i = 0; i < n; ++i) {
                    if (a[i] != blk.GetValue(i)) fail = 1;
                }
            }
            // J(z‖c)=SHAKE256(z‖c,32)
            uint8_t zin[32 + CT_BYTES];
            for (int i = 0; i < 32; ++i) zin[i] = zStack[i];
            for (int off = 0; off < CT_BYTES; off += POLY_DU_BYTES) {
                int n = POLY_DU_BYTES;
                if (off + n > CT_BYTES) n = CT_BYTES - off;
                DataCopy(blk, cG[off], n);
                PipeBarrier<PIPE_ALL>();
                for (int i = 0; i < n; ++i) zin[32 + off + i] = blk.GetValue(i);
            }
            uint8_t kBar[32];
            F203SeDeviceKeccak::Shake256OneShot(kBar, 32, zin, 32 + CT_BYTES);
            // 常数时间 cmov：fail→K̄ else K′
            uint8_t mask = static_cast<uint8_t>(0u - fail);
            auto kLocal = kOutBuf.Get<uint8_t>();
            for (int i = 0; i < 32; ++i) {
                uint8_t out = static_cast<uint8_t>(kPrime[i] ^ (mask & (kPrime[i] ^ kBar[i])));
                kLocal.SetValue(i, out);
            }
            PipeBarrier<PIPE_ALL>();
            DataCopy(kG, kLocal, K_BYTES);
            PipeBarrier<PIPE_ALL>();
        }
        (void)wHatG;
        (void)wG;
    }

private:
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

    __aicore__ inline int32_t DecompressD(int32_t c, int d)
    {
        return (c * kQ + (1 << (d - 1))) >> d;
    }

    __aicore__ inline int32_t Compress1(int32_t u)
    {
        int64_t x = static_cast<int64_t>(u) % kQ;
        if (x < 0) {
            x += kQ;
        }
        uint32_t d0 = static_cast<uint32_t>((x * 1290168LL) & 0xFFFFFFFFULL);
        return static_cast<int32_t>(((d0 + (1u << 30)) & 0xFFFFFFFFu) >> 31);
    }

    /**
     * Alg.8 SamplePolyCBD_η=2：prf[128] → data[256] ∈[0,q)。
     * 与 AE-P / host golden build_re 同式。
     */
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
    TBuf<TPosition::VECCALC> bytesBuf, ekBuf, kOutBuf, cCmpBuf;
};

/**
 * @brief 多实例入口：blockDim=N 时 AIV[bid] 跑第 bid 份完整 Decaps。
 * @param nInst 实例数（与 Host blockDim 一致；bid>=nInst 早退）
 */
extern "C" __global__ __aicore__ void aiv_decaps(
    GM_ADDR dkKemGm, GM_ADDR cGm, GM_ADDR rootsGm, GM_ADDR mapGm, GM_ADDR invRootsGm,
    GM_ADDR invMapGm, GM_ADDR gammaGm, GM_ADDR sHatGm, GM_ADDR uGm, GM_ADDR vGm, GM_ADDR uHatGm,
    GM_ADDR wHatGm, GM_ADDR wGm, GM_ADDR yGm, GM_ADDR e1Gm, GM_ADDR e2Gm, GM_ADDR aHatGm,
    GM_ADDR tHatGm, GM_ADDR yHatGm, GM_ADDR cPrimeGm, GM_ADDR kGm, GM_ADDR metaGm,
    uint32_t nCores, uint32_t phase)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t bid = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (phase == kem_shard::kPhaseFull) {
        const uint32_t nInst = nCores == 0u ? 1u : nCores;
        if (bid < 0 || static_cast<uint32_t>(bid) >= nInst) return;
        const uint32_t u = static_cast<uint32_t>(bid);
        AivDecaps kernel;
        kernel.Run(dkKemGm + u * DK_KEM_BYTES, cGm + u * CT_BYTES, rootsGm, mapGm, invRootsGm,
                   invMapGm, gammaGm, sHatGm + u * (K * N * 4), uGm + u * (K * N * 4),
                   vGm + u * (N * 4), uHatGm + u * (K * N * 4), wHatGm + u * (N * 4),
                   wGm + u * (N * 4), yGm + u * (K * N * 4), e1Gm + u * (K * N * 4),
                   e2Gm + u * (N * 4), aHatGm + u * (K * K * N * 4), tHatGm + u * (K * N * 4),
                   yHatGm + u * (K * N * 4), cPrimeGm + u * CT_BYTES, kGm + u * K_BYTES,
                   metaGm + u * kem_shard::kMetaBytes, nCores, phase, bid);
        return;
    }
    if (bid < 0 || static_cast<uint32_t>(bid) >= nCores) return;
    AivDecaps kernel;
    kernel.Run(dkKemGm, cGm, rootsGm, mapGm, invRootsGm, invMapGm, gammaGm, sHatGm, uGm, vGm,
               uHatGm, wHatGm, wGm, yGm, e1Gm, e2Gm, aHatGm, tHatGm, yHatGm, cPrimeGm, kGm,
               metaGm, nCores, phase, bid);
}
