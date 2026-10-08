/**
 * @file aiv_slh_keygen.cpp
 * @brief AscendC AIV：SLH-DSA-SHAKE-128s/f KeyGen / WOTS / Sign / Verify 实验核。
 *
 * meta[0]=ParamId  meta[1]=Mode  meta[2]=msg_len  meta[3]=sig_len 或 verify 结果
 *
 * keybuf[64]  : keygen seeds[48] / sign sk[64] / verify pk[32]
 * sigbuf[max] : keygen pk[32] / sign·verify σ
 * auxbuf[64]  : keygen sk[64] / sign msg||addrnd / verify msg
 */
#include "slh_shake_keygen.hpp"

#include <cstdint>

extern "C" __global__ __aicore__ void aiv_slh_keygen(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
                                                     GM_ADDR meta)
{
    if (AscendC::GetBlockIdx() != 0U) {
        return;
    }

    __gm__ uint8_t *gKey = reinterpret_cast<__gm__ uint8_t *>(keybuf);
    __gm__ uint8_t *gSig = reinterpret_cast<__gm__ uint8_t *>(sigbuf);
    __gm__ uint8_t *gAux = reinterpret_cast<__gm__ uint8_t *>(auxbuf);
    __gm__ uint32_t *gMeta = reinterpret_cast<__gm__ uint32_t *>(meta);

    const slh128::ParamId id =
        (gMeta[0] == 1U) ? slh128::ParamId::Shake128f : slh128::ParamId::Shake128s;
    const uint32_t mode = gMeta[1];
    const uint32_t msgLen = gMeta[2];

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
        gMeta[3] = slh128::kPkBytes;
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
        gMeta[3] = slh128::kN;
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
        gMeta[3] = slen;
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
        gMeta[3] = static_cast<uint32_t>(slh128::VerifyInternal(id, pk, msg, ml, sig, want));
        return;
    }
}

#ifndef __CCE_KT_TEST__
extern "C" void aiv_slh_keygen_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,
                                  uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta)
{
    aiv_slh_keygen<<<blockDim, l2ctrl, stream>>>(keybuf, sigbuf, auxbuf, meta);
}
#endif
