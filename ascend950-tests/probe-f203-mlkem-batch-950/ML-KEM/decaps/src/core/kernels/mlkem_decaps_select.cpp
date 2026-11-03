/**
 * ML-KEM Decaps 批处理 — CCA 恒定时间选择核。
 *
 * 比较原 ct 与重封装 ct 的差；一致则输出「真」ss，否则输出伪随机 fallback。
 * 与 decrypt / re-encaps 分离，避免把选择逻辑揉进解密主循环。
 */
#include "kernel_operator.h"
#define PQC_MLKEM_TILING_FN __aicore__ inline
#include "../include/pqc/mlkem_flow_tiling.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace {
__simd_vf__ inline void CiphertextDifference(__ubuf__ uint32_t* a,
                                             __ubuf__ uint32_t* b,
                                             __ubuf__ uint32_t* maximum,
                                             uint32_t words) {
    using namespace AscendC::Reg;
    MaskReg all = CreateMask<uint32_t>();
    RegTensor<uint32_t> difference;
    Duplicate(difference, 0U);
    uint32_t remaining = words;
#pragma nounroll
    for (uint16_t offset = 0; offset < words; offset += 64) {
        MaskReg m = UpdateMask<uint32_t>(remaining);
        RegTensor<uint32_t> index, u, v;
        Arange((RegTensor<int32_t>&) index, int32_t(0));
        Adds(index, index, uint32_t(offset), m);
        Duplicate(u, 0U);
        Duplicate(v, 0U);
        Gather(u, a, index, m);
        Gather(v, b, index, m);
        Xor(u, u, v, all);
        Or(difference, difference, u, all);
    }
    Reduce<AscendC::Reg::ReduceType::MAX>(difference, difference, all);
    StoreAlign(maximum, difference, all);
}
__simd_vf__ inline void SelectSecret(__ubuf__ uint32_t* out,
                                     __ubuf__ uint32_t* good,
                                     __ubuf__ uint32_t* fallback,
                                     uint32_t reject) {
    using namespace AscendC::Reg;
    uint32_t count = 8;
    MaskReg mask = UpdateMask<uint32_t>(count);
    RegTensor<uint32_t> a, b, c, t;
    LoadAlign(a, good);
    LoadAlign(b, fallback);
    Duplicate(c, reject);
    Xor(t, a, b, mask);
    And(t, t, c, mask);
    Xor(a, a, t, mask);
    StoreAlign(out, a, mask);
}
} // namespace
#endif
// 【设备入口】批 Decaps CCA 选择：比较 CT 与重封装 CT，输出 ss。
extern "C" __global__ __aicore__ void mlkem_decaps_select(GM_ADDR input,
                                                          GM_ADDR reencrypted,
                                                          GM_ADDR preStatus,
                                                          GM_ADDR status,
                                                          GM_ADDR output,
                                                          GM_ADDR matrix,
                                                          PqcMlkemFlowTiling t) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    if ASCEND_IS_AIC {
        return;
    }
    using namespace AscendC;
    using namespace pqc_mlkem_flow;
    TPipe pipe;
    TBuf<TPosition::VECCALC> ab, bb, mb, kb, sb;
    pipe.InitBuffer(ab, 2048);
    pipe.InitBuffer(bb, 2048);
    pipe.InitBuffer(mb, 256);
    pipe.InitBuffer(kb, 512);
    pipe.InitBuffer(sb, 32);
    const uint32_t ct = CiphertextBytes(t.parameterSet), sk = SecretKeyBytes(t.parameterSet);
    for (uint32_t r = GetBlockIdx(); r < uint32_t(t.batch); r += t.blocks) {
        GlobalTensor<uint32_t> a, b, m, src, dst;
        GlobalTensor<int32_t> code, finalStatus;
        a.SetGlobalBuffer((__gm__ uint32_t*) (input + uint64_t(r) * (sk + ct) + sk));
        b.SetGlobalBuffer((__gm__ uint32_t*) (reencrypted + uint64_t(r) * (ct + 32)));
        DataCopy(ab.Get<uint32_t>(), a, ct / 4);
        DataCopy(bb.Get<uint32_t>(), b, ct / 4);
        PipeBarrier<PIPE_ALL>();
        CiphertextDifference((__ubuf__ uint32_t*) ab.Get<uint32_t>().GetPhyAddr(),
                             (__ubuf__ uint32_t*) bb.Get<uint32_t>().GetPhyAddr(),
                             (__ubuf__ uint32_t*) mb.Get<uint32_t>().GetPhyAddr(),
                             ct / 4);
        PipeBarrier<PIPE_ALL>();
        const uint32_t difference = mb.Get<uint32_t>().GetValue(0);
        const uint32_t reject = 0U - ((difference | (0U - difference)) >> 31);
        src.SetGlobalBuffer((__gm__ uint32_t*) (reencrypted + uint64_t(r) * (ct + 32) + ct));
        DataCopy(kb.Get<uint32_t>(), src, 8);
        src.SetGlobalBuffer(
            (__gm__ uint32_t*) (matrix + uint64_t(t.batch) * (MatrixStride(t.parameterSet) + 32) +
                                uint64_t(r) * 32));
        DataCopy(kb.Get<uint32_t>()[64 - 8], src, 8);
        PipeBarrier<PIPE_ALL>();
        SelectSecret((__ubuf__ uint32_t*) kb.Get<uint32_t>()[8].GetPhyAddr(),
                     (__ubuf__ uint32_t*) kb.Get<uint32_t>().GetPhyAddr(),
                     (__ubuf__ uint32_t*) kb.Get<uint32_t>()[56].GetPhyAddr(),
                     reject);
        PipeBarrier<PIPE_ALL>();
        dst.SetGlobalBuffer((__gm__ uint32_t*) (output + uint64_t(r) * 32));
        DataCopy(dst, kb.Get<uint32_t>()[8], 8);
        code.SetGlobalBuffer((__gm__ int32_t*) (preStatus + uint64_t(r) * 32));
        DataCopy(sb.Get<int32_t>(), code, 8);
        PipeBarrier<PIPE_ALL>();
        finalStatus.SetGlobalBuffer((__gm__ int32_t*) (status + uint64_t(r) * 32));
        DataCopy(finalStatus, sb.Get<int32_t>(), 8);
        PipeBarrier<PIPE_ALL>();
    }
    Duplicate(ab.Get<uint32_t>(), 0U, 512);
    Duplicate(bb.Get<uint32_t>(), 0U, 512);
    Duplicate(kb.Get<uint32_t>(), 0U, 128);
    Duplicate(mb.Get<uint32_t>(), 0U, 64);
    PipeBarrier<PIPE_ALL>();
#endif
}
