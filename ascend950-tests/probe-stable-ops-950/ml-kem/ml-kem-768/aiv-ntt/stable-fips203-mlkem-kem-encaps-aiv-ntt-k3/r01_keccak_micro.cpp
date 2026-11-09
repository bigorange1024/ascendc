/**
 * R01 微基准核：同一 launch 内对比 PermuteFast vs KeccakSinglePermutation。
 * GM out[4] = {cycles_scalar, cycles_vf, iters, version=1}
 */
#include "kernel_operator.h"
#include "keccak_f1600.h"
#include "keccak_single.hpp"

using namespace AscendC;

class R01KeccakMicro {
public:
    __aicore__ inline void Run(GM_ADDR outGm)
    {
        pipe.InitBuffer(outBuf, 4 * 8);
        auto outLoc = outBuf.Get<uint64_t>();
        GlobalTensor<uint64_t> out;
        out.SetGlobalBuffer(reinterpret_cast<__gm__ uint64_t *>(outGm), 4);
#if !(defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510)
        outLoc.SetValue(0, 0);
        outLoc.SetValue(1, 0);
        outLoc.SetValue(2, 0);
        outLoc.SetValue(3, 2ULL);
        PipeBarrier<PIPE_ALL>();
        DataCopy(out, outLoc, 4);
        PipeBarrier<PIPE_ALL>();
        return;
#else
        constexpr int kIters = 64;
        pipe.InitBuffer(stateBuf, 64 * 4);
        pipe.InitBuffer(tableBuf, ascend_pqc::kKeccakSingleTableWords * 4);
        auto state = stateBuf.Get<uint32_t>();
        auto table = tableBuf.Get<uint32_t>();

        const uint32_t rcLo[24] = {
            1,      0x8082, 0x808a,     0x80008000, 0x808b,     0x80000001, 0x80008081, 0x8009,
            0x8a,   0x88,   0x80008009, 0x8000000a, 0x8000808b, 0x8b,       0x8089,     0x8003,
            0x8002, 0x80,   0x800a,     0x8000000a, 0x80008081, 0x8080,     0x80000001, 0x80008008};
        const uint32_t rcHi[24] = {0,          0,          0x80000000, 0x80000000, 0,
                                   0,          0x80000000, 0x80000000, 0,          0,
                                   0,          0,          0,          0x80000000, 0x80000000,
                                   0x80000000, 0x80000000, 0x80000000, 0,          0x80000000,
                                   0x80000000, 0x80000000, 0,          0x80000000};
        ascend_pqc::InitKeccakSingleTables(table, rcLo, rcHi);

        uint64_t a[25];
        for (int i = 0; i < 25; ++i) {
            a[i] = 0x9e3779b97f4a7c15ULL * static_cast<uint64_t>(i + 1);
        }
        for (int i = 0; i < 4; ++i) {
            KeccakF1600Kernel::PermuteFast(a);
        }
        for (int i = 0; i < 25; ++i) {
            state.SetValue(2 * i, static_cast<uint32_t>(a[i] & 0xffffffffU));
            state.SetValue(2 * i + 1, static_cast<uint32_t>(a[i] >> 32));
        }
        PipeBarrier<PIPE_ALL>();
        for (int i = 0; i < 4; ++i) {
            ascend_pqc::KeccakSinglePermutation(
                reinterpret_cast<__ubuf__ uint32_t *>(state.GetPhyAddr()),
                reinterpret_cast<__ubuf__ uint32_t *>(table.GetPhyAddr()));
            PipeBarrier<PIPE_ALL>();
        }

        int64_t t0 = AscendC::GetSystemCycle();
        for (int i = 0; i < kIters; ++i) {
            KeccakF1600Kernel::PermuteFast(a);
        }
        int64_t t1 = AscendC::GetSystemCycle();

        for (int i = 0; i < 25; ++i) {
            state.SetValue(2 * i, static_cast<uint32_t>(a[i] & 0xffffffffU));
            state.SetValue(2 * i + 1, static_cast<uint32_t>(a[i] >> 32));
        }
        PipeBarrier<PIPE_ALL>();
        int64_t t2 = AscendC::GetSystemCycle();
        for (int i = 0; i < kIters; ++i) {
            ascend_pqc::KeccakSinglePermutation(
                reinterpret_cast<__ubuf__ uint32_t *>(state.GetPhyAddr()),
                reinterpret_cast<__ubuf__ uint32_t *>(table.GetPhyAddr()));
            PipeBarrier<PIPE_ALL>();
        }
        int64_t t3 = AscendC::GetSystemCycle();

        const uint64_t cs = static_cast<uint64_t>((t1 > t0) ? (t1 - t0) : 0);
        const uint64_t cv = static_cast<uint64_t>((t3 > t2) ? (t3 - t2) : 0);
        outLoc.SetValue(0, cs);
        outLoc.SetValue(1, cv);
        outLoc.SetValue(2, static_cast<uint64_t>(kIters));
        outLoc.SetValue(3, 1ULL);
        PipeBarrier<PIPE_ALL>();
        DataCopy(out, outLoc, 4);
        PipeBarrier<PIPE_ALL>();
#endif
    }

private:
    TPipe pipe;
    TBuf<> stateBuf;
    TBuf<> tableBuf;
    TBuf<> outBuf;
};

extern "C" __global__ __aicore__ void r01_keccak_micro(GM_ADDR outGm)
{
    R01KeccakMicro op;
    op.Run(outGm);
}
