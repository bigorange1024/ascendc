/**
 * @file aiv_slh_keygen.cpp
 * @brief AscendC AIV：SLH-DSA-SHAKE-128s/f KeyGen / WOTS / Sign / Verify。
 *
 * MULTI_INST：blockDim=N；AIV[bid] 跑第 bid 份完整用例（bid≥nInst 则 return）。
 * 缓冲按实例步进：key@64 · aux@64 · sig@kMaxSig · meta@32。
 *
 * meta 槽 32B（8×uint32）：[0]=ParamId [1]=Mode [2]=msg_len [3]=sig_len 或 verify 结果；
 * 余下填 0。写出用 UB→GM DataCopy（禁标量 `__gm__` 写 meta[3]，MULTI_INST NPU 会丢/假绿）。
 */
#include "kernel_operator.h"
#include "slh_shake_keygen.hpp"

#include <cstdint>

namespace {
constexpr uint32_t kKeyStride = 64U;
constexpr uint32_t kAuxStride = 64U;
/** MULTI_INST 设备 meta 槽宽（字节）；须 ≡0 mod 32。Host 紧凑落盘仍只取前 16B 语义字。 */
constexpr uint32_t kMetaStrideBytes = 32U;
constexpr uint32_t kMetaStrideWords = kMetaStrideBytes / 4U;

/**
 * 写一整颗 32B meta 槽（PipeBarrier + DataCopy）。
 * @param gMeta 本实例 meta 基址（32B 对齐）
 * @param w0..w3 业务四字；其余四字置 0
 */
__aicore__ inline void WriteMetaSlot32(__gm__ uint32_t *gMeta, uint32_t w0, uint32_t w1, uint32_t w2,
                                       uint32_t w3)
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> buf;
    pipe.InitBuffer(buf, static_cast<uint32_t>(kMetaStrideBytes));
    AscendC::LocalTensor<uint32_t> ub = buf.Get<uint32_t>();
    ub.SetValue(0, w0);
    ub.SetValue(1, w1);
    ub.SetValue(2, w2);
    ub.SetValue(3, w3);
    for (uint32_t i = 4; i < kMetaStrideWords; ++i) {
        ub.SetValue(static_cast<int32_t>(i), 0U);
    }
    AscendC::GlobalTensor<uint32_t> gt;
    gt.SetGlobalBuffer(gMeta, kMetaStrideWords);
    AscendC::PipeBarrier<PIPE_ALL>();
    AscendC::DataCopy(gt, ub, static_cast<int32_t>(kMetaStrideWords));
    AscendC::PipeBarrier<PIPE_ALL>();
}
} // namespace

extern "C" __global__ __aicore__ void aiv_slh_keygen(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
                                                     GM_ADDR meta, uint32_t nInst)
{
    /* AIV_ONLY：ccec MIX 下 AIC 会同 bid 跑本核并竞态写 meta */
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (g_coreType == AscendC::AIC) {
        return;
    }
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nInst) {
        return;
    }

    __gm__ uint8_t *gKey = reinterpret_cast<__gm__ uint8_t *>(keybuf) + bid * kKeyStride;
    __gm__ uint8_t *gSig =
        reinterpret_cast<__gm__ uint8_t *>(sigbuf) + bid * slh128::kMaxSig;
    __gm__ uint8_t *gAux = reinterpret_cast<__gm__ uint8_t *>(auxbuf) + bid * kAuxStride;
    __gm__ uint32_t *gMeta =
        reinterpret_cast<__gm__ uint32_t *>(meta) + bid * kMetaStrideWords;

    const uint32_t meta0 = gMeta[0];
    const uint32_t meta1 = gMeta[1];
    const uint32_t meta2 = gMeta[2];
    const slh128::ParamId id =
        (meta0 == 1U) ? slh128::ParamId::Shake128f : slh128::ParamId::Shake128s;
    const uint32_t mode = meta1;
    const uint32_t msgLen = meta2;

    if (mode == static_cast<uint32_t>(slh128::Mode::Keygen)) {
        uint8_t seed3[slh128::kSeedTriple];
        uint8_t pk[slh128::kPkBytes];
        uint8_t sk[slh128::kSkBytes];
        for (uint32_t i = 0; i < slh128::kSeedTriple; ++i) {
            seed3[i] = gKey[i];
        }
        slh128::KeygenInternal(id, seed3, pk, sk);
        for (uint32_t i = 0; i < slh128::kPkBytes; ++i) {
            gSig[i] = pk[i];
        }
        for (uint32_t i = 0; i < slh128::kSkBytes; ++i) {
            gAux[i] = sk[i];
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, slh128::kPkBytes);
        return;
    }

    if (mode == static_cast<uint32_t>(slh128::Mode::Wots)) {
        uint8_t seed3[slh128::kSeedTriple];
        uint8_t wots[slh128::kN];
        for (uint32_t i = 0; i < slh128::kSeedTriple; ++i) {
            seed3[i] = gKey[i];
        }
        slh128::WotsPkgenLeaf0(id, seed3, wots);
        for (uint32_t i = 0; i < slh128::kN; ++i) {
            gSig[i] = wots[i];
        }
        for (uint32_t i = slh128::kN; i < slh128::kPkBytes; ++i) {
            gSig[i] = 0;
        }
        for (uint32_t i = 0; i < slh128::kSkBytes; ++i) {
            gAux[i] = 0;
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, slh128::kN);
        return;
    }

    if (mode == static_cast<uint32_t>(slh128::Mode::Sign)) {
        uint8_t sk[slh128::kSkBytes];
        uint8_t msg[slh128::kMaxMsg];
        uint8_t addrnd[slh128::kN];
        uint8_t sig[slh128::kMaxSig];
        for (uint32_t i = 0; i < slh128::kSkBytes; ++i) {
            sk[i] = gKey[i];
        }
        const uint32_t ml = (msgLen > slh128::kMaxMsg) ? slh128::kMaxMsg : msgLen;
        for (uint32_t i = 0; i < ml; ++i) {
            msg[i] = gAux[i];
        }
        for (uint32_t i = 0; i < slh128::kN; ++i) {
            addrnd[i] = gAux[slh128::kMaxMsg + i];
        }
        const uint32_t slen = slh128::SignInternal(id, sk, msg, ml, addrnd, sig);
        for (uint32_t i = 0; i < slen; ++i) {
            gSig[i] = sig[i];
        }
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, slen);
        return;
    }

    if (mode == static_cast<uint32_t>(slh128::Mode::Verify)) {
        uint8_t pk[slh128::kPkBytes];
        uint8_t msg[slh128::kMaxMsg];
        uint8_t sig[slh128::kMaxSig];
        for (uint32_t i = 0; i < slh128::kPkBytes; ++i) {
            pk[i] = gKey[i];
        }
        const uint32_t ml = (msgLen > slh128::kMaxMsg) ? slh128::kMaxMsg : msgLen;
        for (uint32_t i = 0; i < ml; ++i) {
            msg[i] = gAux[i];
        }
        const uint32_t want = slh128::SigBytes(id);
        for (uint32_t i = 0; i < want; ++i) {
            sig[i] = gSig[i];
        }
        const uint32_t result =
            static_cast<uint32_t>(slh128::VerifyInternal(id, pk, msg, ml, sig, want));
        WriteMetaSlot32(gMeta, meta0, meta1, meta2, result);
        return;
    }
}

#ifndef __CCE_KT_TEST__
extern "C" void aiv_slh_keygen_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,
                                  uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta, uint32_t nInst)
{
    aiv_slh_keygen<<<blockDim, l2ctrl, stream>>>(keybuf, sigbuf, auxbuf, meta, nInst);
}
#endif
