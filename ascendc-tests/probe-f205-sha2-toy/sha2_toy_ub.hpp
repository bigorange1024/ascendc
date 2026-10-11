/**
 * @file sha2_toy_ub.hpp
 * @brief SHA2 toy：按 SHA2_MODE 跑标量 / seeded / multi-buffer / 批 / 多 AIV / SHA-512。
 *
 * 模式（编译期 -DSHA2_MODE_*）：
 *   S0  标量 OneShot 基线
 *   S1  state_seeded（第一块 PK.seed‖0 预吸收）
 *   S3  轮函数 ×4 展开（同 S0 路径，编译开关 SHA256_ROUND_UNROLL4）
 *   S4  BE 字宽装载（同 S0，SHA256_BE_WIDE）
 *   B0  N×标量 OneShot（批标尺）
 *   MB4 / MB8  multi-buffer L 路短消息
 *   PI  负对照：多余 TPipe/UB 搬运后再标量哈希
 *   AIV 多核分片（每核处理 batch 中一部分）
 *   H512 SHA-512 标量 OneShot
 */
#pragma once

#include "auto_gen/toy_active_case.h"
#include "kernel_operator.h"
#include "sha256_mb.hpp"
#include "sha256_scalar.hpp"
#include "sha512_scalar.hpp"
#include "sha2_tiling_data.h"

namespace Sha2Toy {

__aicore__ inline uint32_t CmpDigest(const uint8_t *got, const uint8_t *ref, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        if (got[i] != ref[i]) {
            return 0U;
        }
    }
    return 1U;
}

/** S0/S3/S4：单条（或逐条）标量 SHA-256 OneShot。 */
__aicore__ inline uint32_t RunScalarSha256()
{
    uint32_t pass = 1U;
    for (uint32_t b = 0; b < Sha2ToyActive::kBatch; ++b) {
        const uint8_t *msg = Sha2ToyActive::kX + b * Sha2ToyActive::kMaxMsgLen;
        const uint32_t len = Sha2ToyActive::kLengths[b];
        uint8_t dig[32];
        Sha2Kernel::Sha256OneShot(dig, msg, len);
        const uint8_t *gold = Sha2ToyActive::kGoldenY + b * Sha2ToyActive::kOutLen;
        if (CmpDigest(dig, gold, Sha2ToyActive::kOutLen) == 0U) {
            pass = 0U;
        }
    }
    return pass;
}

/**
 * S1：消息布局 = pkSeed(n) ‖ zeros(64-n) ‖ rest；设备用 SeedState + FromSeeded。
 * Host golden = sha256(完整布局)。kPkSeedLen / kRestOff 由 gen_data 写入头文件。
 */
__aicore__ inline uint32_t RunSeededSha256()
{
#if defined(SHA2_MODE_S1)
    uint32_t seeded[8];
    Sha2Kernel::Sha256SeedState(seeded, Sha2ToyActive::kX, Sha2ToyActive::kPkSeedLen);
    const uint8_t *rest = Sha2ToyActive::kX + Sha2ToyActive::kRestOff;
    const uint32_t restLen = Sha2ToyActive::kLengths[0] - Sha2ToyActive::kRestOff;
    uint8_t dig[32];
    Sha2Kernel::Sha256OneShotFromSeeded(dig, seeded, rest, restLen);
    return CmpDigest(dig, Sha2ToyActive::kGoldenY, Sha2ToyActive::kOutLen);
#else
    return RunScalarSha256();
#endif
}

/** B0：与 S0 相同算法，语义上强调批标尺（N×OneShot）。 */
__aicore__ inline uint32_t RunBatchScalar()
{
    return RunScalarSha256();
}

template <uint32_t L>
__aicore__ inline uint32_t RunMbSha256()
{
    if (Sha2ToyActive::kBatch < L || (Sha2ToyActive::kBatch % L) != 0U) {
        return 0U;
    }
    /* 要求 batch 为 L 的倍数、等长且填充后单块（len < 56） */
    const uint32_t groups = Sha2ToyActive::kBatch / L;
    uint32_t pass = 1U;
    for (uint32_t g = 0; g < groups; ++g) {
        const uint8_t *msgs[L];
        uint8_t out[L][32];
        const uint32_t base = g * L;
        const uint32_t msgLen = Sha2ToyActive::kLengths[base];
        for (uint32_t lane = 0; lane < L; ++lane) {
            if (Sha2ToyActive::kLengths[base + lane] != msgLen) {
                return 0U;
            }
            msgs[lane] = Sha2ToyActive::kX + (base + lane) * Sha2ToyActive::kMaxMsgLen;
        }
        if (Sha2Kernel::Sha256MbOneShotShort<L>(out, msgs, msgLen) == 0U) {
            return 0U;
        }
        for (uint32_t lane = 0; lane < L; ++lane) {
            const uint8_t *gold = Sha2ToyActive::kGoldenY + (base + lane) * Sha2ToyActive::kOutLen;
            if (CmpDigest(out[lane], gold, Sha2ToyActive::kOutLen) == 0U) {
                pass = 0U;
            }
        }
    }
    return pass;
}

/** PI：故意经 TPipe/UB 往返拷贝后再标量哈希（负对照批壳开销）。 */
__aicore__ inline uint32_t RunPiShell()
{
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> xBuf;
    AscendC::TBuf<AscendC::TPosition::VECCALC> yBuf;
    const uint32_t xBytes = Sha2ToyActive::kXBytes > 0U ? Sha2ToyActive::kXBytes : 1U;
    const uint32_t yBytes = Sha2ToyActive::kYBytes > 0U ? Sha2ToyActive::kYBytes : 1U;
    pipe.InitBuffer(xBuf, (xBytes + 31U) & ~31U);
    pipe.InitBuffer(yBuf, (yBytes + 31U) & ~31U);
    AscendC::LocalTensor<uint8_t> xUb = xBuf.Get<uint8_t>();
    AscendC::LocalTensor<uint8_t> yUb = yBuf.Get<uint8_t>();

    for (uint32_t i = 0; i < Sha2ToyActive::kXBytes; ++i) {
        xUb.SetValue(i, Sha2ToyActive::kX[i]);
    }
    AscendC::PipeBarrier<PIPE_ALL>();

    uint32_t pass = 1U;
    for (uint32_t b = 0; b < Sha2ToyActive::kBatch; ++b) {
        uint8_t msgStack[64];
        const uint32_t len = Sha2ToyActive::kLengths[b];
        const uint32_t off = b * Sha2ToyActive::kMaxMsgLen;
        for (uint32_t i = 0; i < len && i < 64U; ++i) {
            msgStack[i] = xUb.GetValue(off + i);
        }
        uint8_t dig[32];
        Sha2Kernel::Sha256OneShot(dig, msgStack, len);
        for (uint32_t i = 0; i < Sha2ToyActive::kOutLen; ++i) {
            yUb.SetValue(b * Sha2ToyActive::kOutLen + i, dig[i]);
        }
    }
    AscendC::PipeBarrier<PIPE_ALL>();
    for (uint32_t i = 0; i < Sha2ToyActive::kYBytes; ++i) {
        if (yUb.GetValue(i) != Sha2ToyActive::kGoldenY[i]) {
            pass = 0U;
        }
    }
    return pass;
}

/** AIV：本核处理 msg_idx % blockDim == blockIdx 的消息。 */
__aicore__ inline uint32_t RunAivShard(uint32_t blockDim)
{
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= blockDim) {
        return 1U;
    }
    uint32_t pass = 1U;
    for (uint32_t b = bid; b < Sha2ToyActive::kBatch; b += blockDim) {
        const uint8_t *msg = Sha2ToyActive::kX + b * Sha2ToyActive::kMaxMsgLen;
        const uint32_t len = Sha2ToyActive::kLengths[b];
        uint8_t dig[32];
        Sha2Kernel::Sha256OneShot(dig, msg, len);
        const uint8_t *gold = Sha2ToyActive::kGoldenY + b * Sha2ToyActive::kOutLen;
        if (CmpDigest(dig, gold, Sha2ToyActive::kOutLen) == 0U) {
            pass = 0U;
        }
    }
    return pass;
}

__aicore__ inline uint32_t RunSha512()
{
    uint32_t pass = 1U;
    for (uint32_t b = 0; b < Sha2ToyActive::kBatch; ++b) {
        const uint8_t *msg = Sha2ToyActive::kX + b * Sha2ToyActive::kMaxMsgLen;
        const uint32_t len = Sha2ToyActive::kLengths[b];
        uint8_t dig[64];
        Sha2Kernel::Sha512OneShot(dig, msg, len);
        const uint8_t *gold = Sha2ToyActive::kGoldenY + b * Sha2ToyActive::kOutLen;
        if (CmpDigest(dig, gold, Sha2ToyActive::kOutLen) == 0U) {
            pass = 0U;
        }
    }
    return pass;
}

__aicore__ inline uint32_t RunActiveCase(uint32_t blockDim)
{
#if defined(SHA2_MODE_S1)
    (void)blockDim;
    return RunSeededSha256();
#elif defined(SHA2_MODE_B0)
    (void)blockDim;
    return RunBatchScalar();
#elif defined(SHA2_MODE_MB4)
    (void)blockDim;
    return RunMbSha256<4U>();
#elif defined(SHA2_MODE_MB8)
    (void)blockDim;
    return RunMbSha256<8U>();
#elif defined(SHA2_MODE_PI)
    (void)blockDim;
    return RunPiShell();
#elif defined(SHA2_MODE_AIV)
    return RunAivShard(blockDim);
#elif defined(SHA2_MODE_H512)
    (void)blockDim;
    return RunSha512();
#else
    /* S0 / S3 / S4 */
    (void)blockDim;
    return RunScalarSha256();
#endif
}

}  // namespace Sha2Toy
