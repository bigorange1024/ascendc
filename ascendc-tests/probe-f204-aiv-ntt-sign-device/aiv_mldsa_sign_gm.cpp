/**
 * @file aiv_mldsa_sign_gm.cpp
 * @brief ML-DSA-87 Sign_internal GM 路径核入口（AIV_ONLY · blockIdx==0）。
 *
 * mlen 经 GM 4 字节小端缓冲区传入（与 host main 写入的 mlen.bin 一致）。
 */
#include "dsa_gm_sign.hpp"

extern "C" __global__ __aicore__ void aiv_mldsa_sign_gm(GM_ADDR sk, GM_ADDR msg, GM_ADDR rnd,
                                                        GM_ADDR sig, GM_ADDR workspace,
                                                        GM_ADDR mlen_buf)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (AscendC::GetBlockIdx() != 0) {
        return;
    }
    // mlen：host 写入的 uint32 little-endian（4B GM）
    __gm__ uint8_t *mlenBytes = reinterpret_cast<__gm__ uint8_t *>(mlen_buf);
    const uint32_t mlen = static_cast<uint32_t>(mlenBytes[0]) |
                          (static_cast<uint32_t>(mlenBytes[1]) << 8) |
                          (static_cast<uint32_t>(mlenBytes[2]) << 16) |
                          (static_cast<uint32_t>(mlenBytes[3]) << 24);
    mldsa87_sign_device::SignInternal(sk, msg, rnd, sig, workspace, mlen);
}
