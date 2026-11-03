/**
 * ML-DSA 设备侧批处理主实现（Sign / Verify 树各有一份）。
 *
 * 主入口：mldsa_flow_independent_batch — 一块 AIV 一个独立请求（Sign 或 Verify）。
 * 另含参数特化入口（sign44/verify44/expand_matrix/prepare 等）与内部 MlDsaFlowKernel。
 * 编译：mldsa_independent.cpp 以 PQC_MLDSA_INDEPENDENT_ONLY 裁剪本文件生成 .so。
 * 禁止与 910 MULTI_INST / aiv-ntt-shard 语义混读。
 */
#include "dsa_ball_vector.hpp"
#include "dsa_challenge.hpp"
#include "dsa_sparse_fused.hpp"
#include "dsa_expand_ntt.hpp"
#ifndef PQC_MLDSA_MANY_Y
#define PQC_MLDSA_MANY_Y 0
#endif
#if PQC_MLDSA_MANY_Y < 0 || PQC_MLDSA_MANY_Y > 1
#error Invalid PQC_MLDSA_MANY_Y
#endif
#if PQC_MLDSA_MANY_Y && (!PQC_MLDSA_DUAL_Y || !PQC_MLDSA_QUAD_Y)
#error PQC_MLDSA_MANY_Y requires selected dual/quad support
#endif
#ifdef PQC_MLDSA_INDEPENDENT_ONLY
#include "mldsa_sparse_vf.hpp"
#endif
#include "kernel_operator.h"
#if PQC_MLDSA_MANY_Y
#include "keccak_many_mask.hpp"
#endif
#include "../include/pqc/tiling.hpp"
#include "vector_math.hpp"
#include "keccak_single.hpp"
#if PQC_MLDSA_DUAL_Y
#include "keccak_dual_mask.hpp"
#endif
#include "mldsa_arithmetic_vf.hpp"
#if PQC_MLDSA_MONT_NTT
#include "mldsa_mont_ntt.hpp"
#endif
#if PQC_MLDSA_FUSED_DOT
#include "mldsa_matrix_dot_vf.hpp"
#if PQC_MLDSA_LAZY_DOT
#include "mldsa_lazy_dot_vf.hpp"
#define MlDsaMatrixDotVF MlDsaLazyDotVF
#endif
#endif
#ifndef PQC_MLDSA_REGISTER_NTT_MASK
#define PQC_MLDSA_REGISTER_NTT_MASK 3
#endif
#if PQC_MLDSA_REGISTER_NTT
#include "mldsa_register_ntt.hpp"
#endif
#include "mldsa_postprocess_vf.hpp"
#if PQC_MLDSA_VECTOR_IO
#include "mldsa_signature_io_vf.hpp"
#endif
#if PQC_MLDSA_SPARSE_WINDOW
#include "mldsa_sparse_window_vf.hpp"
#endif
#ifdef PQC_MLDSA_INDEPENDENT_ONLY
#include "mldsa_norm_vf.hpp"
#endif

namespace ascend_pqc {

namespace {

constexpr uint32_t kShake128Rate = 168;
constexpr uint32_t kShake256Rate = 136;
constexpr int32_t kQ = 8380417;
constexpr int32_t kVerifyDebugOffset =
    kMldsaFlowCt0Poly * kPolynomialDegree * static_cast<int32_t>(sizeof(int32_t));

struct KeccakLane {
    uint32_t lo;
    uint32_t hi;
};

constexpr uint32_t kKeccakRoundConstantLo[24] = {
    0x00000001U, 0x00008082U, 0x0000808aU, 0x80008000U, 0x0000808bU, 0x80000001U,
    0x80008081U, 0x00008009U, 0x0000008aU, 0x00000088U, 0x80008009U, 0x8000000aU,
    0x8000808bU, 0x0000008bU, 0x00008089U, 0x00008003U, 0x00008002U, 0x00000080U,
    0x0000800aU, 0x8000000aU, 0x80008081U, 0x00008080U, 0x80000001U, 0x80008008U};
constexpr uint32_t kKeccakRoundConstantHi[24] = {
    0x00000000U, 0x00000000U, 0x80000000U, 0x80000000U, 0x00000000U, 0x00000000U,
    0x80000000U, 0x80000000U, 0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U,
    0x00000000U, 0x80000000U, 0x80000000U, 0x80000000U, 0x80000000U, 0x80000000U,
    0x00000000U, 0x80000000U, 0x80000000U, 0x80000000U, 0x00000000U, 0x80000000U};
constexpr uint8_t kKeccakRhoCycle[24] = {1,  3,  6,  10, 15, 21, 28, 36, 45, 55, 2,  14,
                                         27, 41, 56, 8,  25, 43, 62, 18, 39, 61, 20, 44};
constexpr uint8_t kKeccakPiLane[24] = {10, 7,  11, 17, 18, 3, 5,  16, 8,  21, 24, 4,
                                       15, 23, 19, 13, 12, 2, 20, 14, 22, 9,  6,  1};

__aicore__ inline KeccakLane LaneXor(const KeccakLane& a, const KeccakLane& b) {
    return {a.lo ^ b.lo, a.hi ^ b.hi};
}

__aicore__ inline KeccakLane
LaneChi(const KeccakLane& a, const KeccakLane& b, const KeccakLane& c) {
    return {a.lo ^ ((~b.lo) & c.lo), a.hi ^ ((~b.hi) & c.hi)};
}

__aicore__ inline KeccakLane RotateLeft(const KeccakLane& value, uint32_t amount) {
    if (amount == 0)
        return value;
    if (amount < 32) {
        return {(value.lo << amount) | (value.hi >> (32U - amount)),
                (value.hi << amount) | (value.lo >> (32U - amount))};
    }
    if (amount == 32)
        return {value.hi, value.lo};
    const uint32_t shift = amount - 32U;
    return {(value.hi << shift) | (value.lo >> (32U - shift)),
            (value.lo << shift) | (value.hi >> (32U - shift))};
}

__aicore__ inline void KeccakF1600Scalar(KeccakLane state[25]) {
    KeccakLane column[5];
    for (uint32_t round = 0; round < 24; ++round) {
#pragma unroll
        for (uint32_t x = 0; x < 5; ++x) {
            KeccakLane value = LaneXor(state[x], state[x + 5]);
            value = LaneXor(value, state[x + 10]);
            value = LaneXor(value, state[x + 15]);
            column[x] = LaneXor(value, state[x + 20]);
        }
        const KeccakLane d0 = LaneXor(column[4], RotateLeft(column[1], 1));
        const KeccakLane d1 = LaneXor(column[0], RotateLeft(column[2], 1));
        const KeccakLane d2 = LaneXor(column[1], RotateLeft(column[3], 1));
        const KeccakLane d3 = LaneXor(column[2], RotateLeft(column[4], 1));
        const KeccakLane d4 = LaneXor(column[3], RotateLeft(column[0], 1));
#pragma unroll
        for (uint32_t y = 0; y < 25; y += 5) {
            state[y] = LaneXor(state[y], d0);
            state[y + 1] = LaneXor(state[y + 1], d1);
            state[y + 2] = LaneXor(state[y + 2], d2);
            state[y + 3] = LaneXor(state[y + 3], d3);
            state[y + 4] = LaneXor(state[y + 4], d4);
        }
        KeccakLane carried = state[1];
#pragma unroll
        for (uint32_t i = 0; i < 24; ++i) {
            const uint32_t lane = kKeccakPiLane[i];
            const KeccakLane next = state[lane];
            state[lane] = RotateLeft(carried, kKeccakRhoCycle[i]);
            carried = next;
        }
#pragma unroll
        for (uint32_t y = 0; y < 25; y += 5) {
            const KeccakLane a0 = state[y];
            const KeccakLane a1 = state[y + 1];
            const KeccakLane a2 = state[y + 2];
            const KeccakLane a3 = state[y + 3];
            const KeccakLane a4 = state[y + 4];
            state[y] = LaneChi(a0, a1, a2);
            state[y + 1] = LaneChi(a1, a2, a3);
            state[y + 2] = LaneChi(a2, a3, a4);
            state[y + 3] = LaneChi(a3, a4, a0);
            state[y + 4] = LaneChi(a4, a0, a1);
        }
        state[0].lo ^= kKeccakRoundConstantLo[round];
        state[0].hi ^= kKeccakRoundConstantHi[round];
    }
}

__aicore__ inline void ClearState(KeccakLane state[25]) {
#pragma unroll
    for (uint32_t i = 0; i < 25; ++i)
        state[i] = {0, 0};
}

__aicore__ inline void XorByte(KeccakLane state[25], uint32_t position, uint8_t value) {
    const uint32_t lane = position >> 3;
    const uint32_t byte = position & 7U;
    if (byte < 4)
        state[lane].lo ^= static_cast<uint32_t>(value) << (8U * byte);
    else
        state[lane].hi ^= static_cast<uint32_t>(value) << (8U * (byte - 4U));
}

__aicore__ inline uint8_t ExtractByte(const KeccakLane state[25], uint32_t position) {
    const uint32_t byte = position & 7U;
    const uint32_t word = byte < 4 ? state[position >> 3].lo : state[position >> 3].hi;
    return static_cast<uint8_t>(word >> (8U * (byte & 3U)));
}

__aicore__ inline void FinalizeShake(KeccakLane state[25], uint32_t position, uint32_t rate) {
    XorByte(state, position, 0x1f);
    XorByte(state, rate - 1, 0x80);
}

__aicore__ inline int32_t ReduceSigned(int32_t value) {
    const int32_t quotient = (value + (1 << 22)) >> 23;
    return value - quotient * kQ;
}

__aicore__ inline int32_t Canonical(int32_t value) {
    value = ReduceSigned(value);
    if (value < 0)
        value += kQ;
    return value;
}

__aicore__ inline bool NormFails(int32_t value, int32_t bound) {
    const int32_t magnitude = value < 0 ? -value : value;
    return magnitude >= bound;
}

__aicore__ inline void Decompose(int32_t value, int32_t gamma2, int32_t& low, int32_t& high) {
    high = (value + 127) >> 7;
    if (gamma2 == (kQ - 1) / 88) {
        high = (high * 11275 + (1 << 23)) >> 24;
        if (high > 43)
            high = 0;
    } else {
        high = (high * 1025 + (1 << 21)) >> 22;
        high &= 15;
    }
    low = value - high * 2 * gamma2;
    if (low > (kQ - 1) / 2)
        low -= kQ;
}

__aicore__ inline int32_t UseHint(int32_t value, int32_t hint, int32_t gamma2) {
    int32_t low = 0;
    int32_t high = 0;
    Decompose(value, gamma2, low, high);
    if (hint == 0)
        return high;
    const int32_t maximum = gamma2 == (kQ - 1) / 88 ? 43 : 15;
    if (low > 0)
        return high == maximum ? 0 : high + 1;
    return high == 0 ? maximum : high - 1;
}

} // namespace

/**
 * MlDsaFlowKernel：单请求 Sign/Verify 状态机（UB 缓冲 + GM 视图）。
 * 950 批主路径经 ProcessIndependent()；旧式多 AIV 协作走 Process()/ParallelSign()。
 */
class MlDsaFlowKernel {
public:
    /** Init：绑定 GM 缓冲、按 operation 分配 UB（hash/NTT/poly cache 等）。 */
    __aicore__ inline void Init(GM_ADDR message,
                                GM_ADDR context,
                                GM_ADDR key,
                                GM_ADDR signature,
                                GM_ADDR randomness,
                                GM_ADDR workspace,
                                GM_ADDR roots,
                                GM_ADDR status,
                                const PqcMldsaFlowTiling& tiling) {
        tiling_ = tiling;
#ifdef PQC_MLDSA_INDEPENDENT_ONLY
        cacheEnabled_ = (tiling_.operation == int(MldsaFlowOperation::SignIndependent) ||
                         tiling_.operation == int(MldsaFlowOperation::VerifyIndependent)) &&
                        (tiling_.startAttempt & 4) != 0;
        manyYEnabled_ = PQC_MLDSA_MANY_Y && cacheEnabled_ &&
                        tiling_.operation == int(MldsaFlowOperation::SignIndependent) &&
                        (tiling_.l == 5 || tiling_.l == 7);
#endif
        message_.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t*>(message),
                                 tiling_.messageBytes > 0 ? tiling_.messageBytes : 1);
        context_.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t*>(context),
                                 tiling_.contextBytes > 0 ? tiling_.contextBytes : 1);
        const bool usesSecretKey =
            tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::SignIndependent) ||
            tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::Sign) ||
            tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::PrepareSign);
        key_.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t*>(key),
                             usesSecretKey ? tiling_.secretKeyBytes : tiling_.publicKeyBytes);
        signature_.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t*>(signature),
                                   ((tiling_.signatureBytes + 31) / 32) * 32);
        randomness_.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t*>(randomness), 32);
        workspace_.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t*>(workspace),
                                   kMldsaFlowWorkspaceBytes /
                                       static_cast<int32_t>(sizeof(int32_t)));
        workspaceBytes_.SetGlobalBuffer(reinterpret_cast<__gm__ uint8_t*>(workspace),
                                        kMldsaFlowWorkspaceBytes);
        roots_.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t*>(roots), kMldsaRootPayloadElements);
        gatherLutGm_.SetGlobalBuffer(reinterpret_cast<__gm__ uint32_t*>(roots) +
                                         kMldsaGatherLutOffset,
                                     kMldsaStageLutElements);
        status_.SetGlobalBuffer(reinterpret_cast<__gm__ int32_t*>(status), 128);

#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        pipe_.InitBuffer(singleStateBuf_, 256);
        pipe_.InitBuffer(hashInputBuf_, manyYEnabled_ ? 6144 : 3072);
        pipe_.InitBuffer(singleTableBuf_, kKeccakSingleTableWords * sizeof(uint32_t));

#endif
        pipe_.InitBuffer(dataBuf_, kPolynomialDegree * sizeof(int32_t));
        pipe_.InitBuffer(rhsBuf_, kPolynomialDegree * sizeof(int32_t));
        pipe_.InitBuffer(accumulatorBuf_, kPolynomialDegree * sizeof(int32_t));
        pipe_.InitBuffer(productBuf_, kPolynomialDegree * sizeof(int32_t));
        pipe_.InitBuffer(termBuf_, kPolynomialDegree * sizeof(int32_t));
        pipe_.InitBuffer(scratchBuf_, kPolynomialDegree * sizeof(int32_t));
        pipe_.InitBuffer(rootsBuf_, kMldsaGatherLutOffset * sizeof(int32_t));
        pipe_.InitBuffer(gatherLutBuf_, kMldsaStageLutElements * sizeof(uint32_t));
        pipe_.InitBuffer(seedBuf_, 512);
        pipe_.InitBuffer(packedBuf_, 1024);
#if PQC_MLDSA_VECTOR_IO
        pipe_.InitBuffer(hintCompactBuf_, 1024);
#endif
#ifdef PQC_MLDSA_INDEPENDENT_ONLY
        pipe_.InitBuffer(polyCacheBuf_, cacheEnabled_ ? kMldsaFlowPolynomialCount * 1024 : 32);
#if PQC_MLDSA_MONT_NTT
        pipe_.InitBuffer(montRootsBuf_, kMldsaRootValueCount * 4);
#endif
#if PQC_MLDSA_SPARSE_WINDOW
        pipe_.InitBuffer(sparseWindowBuf_, 4096);
#endif
#endif
    }

    /**
     * Process：按 tiling.operation 分派（ExpandMatrix / Verify / PrepareSign / ParallelSign）。
     * 独立批路径不走这里，而走 ProcessIndependent()。
     */
    __aicore__ inline void Process() {
        if (tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::ExpandMatrix)) {
            ExpandMatrixParallel();
            return;
        }
        // A negative attempt count is reserved for the simulator-only host
        // synchronization probe.  Run it before loading the NTT tables so the
        // probe measures just GM publication and the 12-AIV team barrier.
        if (tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::Sign) &&
            tiling_.maxAttempts < 0) {
            SignSyncProbe();
            return;
        }
        AscendC::DataCopy(rootsBuf_.Get<int32_t>(), roots_, kMldsaGatherLutOffset);
        AscendC::DataCopy(gatherLutBuf_.Get<uint32_t>(), gatherLutGm_, kMldsaStageLutElements);
        AscendC::PipeBarrier<PIPE_ALL>();
        if (tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::VerifyBatch44)) {
            // Throughput path: one independent request owns one AIV.  Its
            // matrix has already been expanded with all AIVs by the host-side
            // batch pre-stage, avoiding sixteen serial SHAKE128 samplers here.
            Verify();
        } else if (tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::Verify)) {
            if (AscendC::GetBlockIdx() != 0)
                return;
            Verify();
        } else if (tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::PrepareSign)) {
            PrepareSignParallel();
        } else {
            ParallelSign();
        }
    }

#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    __aicore__ inline void EnsureSingleTables() {
        if (singleReady_)
            return;
        if (ArithmeticFlag(4096)) {
            AscendC::DataCopy(singleTableBuf_.Get<int32_t>(),
                              roots_[kMldsaKeccakTableOffset],
                              kMldsaKeccakTableElements);
            AscendC::PipeBarrier<PIPE_ALL>();
        } else
            InitKeccakSingleTables(
                singleTableBuf_.Get<uint32_t>(), kKeccakRoundConstantLo, kKeccakRoundConstantHi);
        singleReady_ = true;
    }
#endif

    __aicore__ inline void KeccakF1600(KeccakLane state[25]) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        EnsureSingleTables();
        auto single = singleStateBuf_.Get<uint32_t>();
        AscendC::PipeBarrier<PIPE_ALL>();
        for (uint32_t i = 0; i < 25; ++i) {
            single.SetValue(2 * i, state[i].lo);
            single.SetValue(2 * i + 1, state[i].hi);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        asc_vf_call<KeccakSinglePermutation>(
            reinterpret_cast<__ubuf__ uint32_t*>(single.GetPhyAddr()),
            reinterpret_cast<__ubuf__ uint32_t*>(singleTableBuf_.Get<uint32_t>().GetPhyAddr()));
        AscendC::PipeBarrier<PIPE_ALL>();
        for (uint32_t i = 0; i < 25; ++i) {
            state[i].lo = single.GetValue(2 * i);
            state[i].hi = single.GetValue(2 * i + 1);
        }
#else
        KeccakF1600Scalar(state);
#endif
    }

    /**
     * ProcessIndependent：950 批主路径（一块 AIV ↔ 一个独立请求）。
     * 可选预载 matrix cache → ExpandMatrix（若未预展开）→ Sign() 或 Verify() → 可选擦除。
     */
    __aicore__ inline void ProcessIndependent() {
        AscendC::DataCopy(rootsBuf_.Get<int32_t>(), roots_, kMldsaGatherLutOffset);
        AscendC::DataCopy(gatherLutBuf_.Get<uint32_t>(), gatherLutGm_, kMldsaStageLutElements);
        AscendC::PipeBarrier<PIPE_ALL>();
#if PQC_MLDSA_MONT_NTT && defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        MlDsaMontRootsVF((__ubuf__ int32_t*) montRootsBuf_.Get<int32_t>().GetPhyAddr(),
                         (__ubuf__ int32_t*) rootsBuf_.Get<int32_t>().GetPhyAddr());
        AscendC::PipeBarrier<PIPE_ALL>();
#endif
        if (cacheEnabled_ && (tiling_.startAttempt & 2) != 0) {
            AscendC::DataCopy(polyCacheBuf_.Get<int32_t>(),
                              workspace_,
                              tiling_.k * tiling_.l * kPolynomialDegree);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
#ifdef PQC_MLDSA_INDEPENDENT_ONLY
        if (ArithmeticFlag(32768) && cacheEnabled_) {
            AscendC::DataCopy(polyCacheBuf_.Get<int32_t>()[kMldsaFlowYPoly * 256],
                              workspace_[kMldsaFlowYPoly * 256],
                              tiling_.l * 256);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
#endif
        if ((tiling_.startAttempt & 2) == 0)
            ExpandMatrix();
        if (tiling_.operation == static_cast<int32_t>(MldsaFlowOperation::SignIndependent))
            Sign();
        else
            Verify();
        // In the independent path startAttempt selects device-side erasure;
        // candidate nonces always begin at zero inside Sign().
        if ((tiling_.startAttempt & 1) != 0) {
            auto zero = dataBuf_.Get<int32_t>();
            AscendC::Duplicate(zero, 0, kPolynomialDegree);
            AscendC::PipeBarrier<PIPE_ALL>();
            for (int offset = 0; offset < kMldsaFlowWorkspaceBytes / int(sizeof(int32_t));
                 offset += kPolynomialDegree)
                AscendC::DataCopy(workspace_[offset], zero, kPolynomialDegree);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        if (cacheEnabled_) {
            AscendC::Duplicate(
                polyCacheBuf_.Get<int32_t>(), 0, kMldsaFlowPolynomialCount * kPolynomialDegree);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }

    /** EraseHashScratch：清 hash 相关 UB，降低敏感残留。 */
    __aicore__ inline void EraseHashScratch() {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::Duplicate(hashInputBuf_.Get<uint32_t>(), 0U, (manyYEnabled_ ? 6144 : 3072) / 4);
        AscendC::Duplicate(singleStateBuf_.Get<uint32_t>(), 0U, 64);
#if PQC_MLDSA_SPARSE_WINDOW && defined(PQC_MLDSA_INDEPENDENT_ONLY)
        AscendC::Duplicate(sparseWindowBuf_.Get<int32_t>(), 0, 1024);
#endif
#if PQC_MLDSA_VECTOR_IO
        AscendC::Duplicate(hintCompactBuf_.Get<uint32_t>(), 0U, 256);
#endif
        AscendC::PipeBarrier<PIPE_ALL>();
#endif
    }

private:
    __aicore__ inline AscendC::GlobalTensor<int32_t> Poly(int32_t index) {
        return workspace_[index * kPolynomialDegree];
    }

    __aicore__ inline void ReadPoly(AscendC::LocalTensor<int32_t> dst, int32_t index) {
#ifdef PQC_MLDSA_INDEPENDENT_ONLY
        if (cacheEnabled_)
            AscendC::Muls(
                dst, polyCacheBuf_.Get<int32_t>()[index * kPolynomialDegree], 1, kPolynomialDegree);
        else
#endif
            AscendC::DataCopy(dst, Poly(index), kPolynomialDegree);
    }
    __aicore__ inline void WritePoly(int32_t index, AscendC::LocalTensor<int32_t> src) {
#ifdef PQC_MLDSA_INDEPENDENT_ONLY
        if (cacheEnabled_)
            AscendC::Muls(
                polyCacheBuf_.Get<int32_t>()[index * kPolynomialDegree], src, 1, kPolynomialDegree);
        else
#endif
            AscendC::DataCopy(Poly(index), src, kPolynomialDegree);
    }

    __aicore__ inline void
    Absorb(KeccakLane state[25], uint32_t& position, uint8_t value, uint32_t rate) {
        XorByte(state, position++, value);
        if (position == rate) {
            KeccakF1600(state);
            position = 0;
        }
    }

    __aicore__ inline void AbsorbLocal(KeccakLane state[25],
                                       uint32_t& position,
                                       AscendC::LocalTensor<uint8_t> input,
                                       uint32_t offset,
                                       uint32_t length,
                                       uint32_t rate) {
        uint32_t i = 0;
        // SHAKE rates are multiples of four. Use little-endian words whenever
        // both the input and sponge position are aligned; retain byte tails.
        if (((offset ^ position) & 3U) == 0) {
            while (i < length && (position & 3U) != 0)
                Absorb(state, position, input.GetValue(offset + i++), rate);
            auto words = input.ReinterpretCast<uint32_t>();
            for (; i + 4 <= length; i += 4) {
                const uint32_t value = words.GetValue((offset + i) >> 2);
                if ((position & 4U) == 0)
                    state[position >> 3].lo ^= value;
                else
                    state[position >> 3].hi ^= value;
                position += 4;
                if (position == rate) {
                    KeccakF1600(state);
                    position = 0;
                }
            }
        }
        for (; i < length; ++i)
            Absorb(state, position, input.GetValue(offset + i), rate);
    }

#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    __aicore__ inline void ClearHashInput(uint32_t bytes) {
        const uint32_t padded = (bytes / kShake256Rate + 1) * kShake256Rate;
        AscendC::Duplicate(hashInputBuf_.Get<uint32_t>(), 0U, (padded + 31) / 32 * 8);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    __aicore__ inline void HashLocalPadded(uint32_t bytes,
                                           AscendC::LocalTensor<uint8_t> output,
                                           uint32_t offset,
                                           uint32_t length) {
        EnsureSingleTables();
        const uint32_t padded = (bytes / kShake256Rate + 1) * kShake256Rate;
        auto input = hashInputBuf_.Get<uint8_t>();
        AscendC::PipeBarrier<PIPE_ALL>();
        input.SetValue(bytes, 0x1f);
        input.SetValue(padded - 1, input.GetValue(padded - 1) ^ 0x80);
        AscendC::PipeBarrier<PIPE_ALL>();
        asc_vf_call<KeccakSingleHash>(
            (__ubuf__ uint32_t*) input.GetPhyAddr(),
            (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr(),
            (__ubuf__ uint32_t*) output.GetPhyAddr() + offset / 4,
            padded / 4,
            length / 4,
            kShake256Rate / 4);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
#endif

    __aicore__ inline void SqueezeLocal(KeccakLane state[25],
                                        uint32_t position,
                                        uint32_t rate,
                                        AscendC::LocalTensor<uint8_t> output,
                                        uint32_t outputOffset,
                                        uint32_t outputBytes) {
        FinalizeShake(state, position, rate);
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(1024) && ((outputOffset | outputBytes) & 3U) == 0) {
            EnsureSingleTables();
            auto single = singleStateBuf_.Get<uint32_t>();
            AscendC::PipeBarrier<PIPE_ALL>();
            for (uint32_t i = 0; i < 25; ++i) {
                single.SetValue(2 * i, state[i].lo);
                single.SetValue(2 * i + 1, state[i].hi);
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            asc_vf_call<KeccakSingleSqueeze>(
                (__ubuf__ uint32_t*) single.GetPhyAddr(),
                (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr(),
                (__ubuf__ uint32_t*) output.GetPhyAddr() + outputOffset / 4,
                outputBytes / 4,
                rate / 4);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        uint32_t generated = 0;
        while (generated < outputBytes) {
            KeccakF1600(state);
            uint32_t i = 0;
            if (((outputOffset + generated) & 3U) == 0) {
                auto words = output.ReinterpretCast<uint32_t>();
                for (; i + 4 <= rate && generated + 4 <= outputBytes; i += 4) {
                    words.SetValue((outputOffset + generated) >> 2,
                                   (i & 4U) == 0 ? state[i >> 3].lo : state[i >> 3].hi);
                    generated += 4;
                }
            }
            for (; i < rate && generated < outputBytes; ++i)
                output.SetValue(outputOffset + generated++, ExtractByte(state, i));
        }
    }

    /** HashPublicKeyAndMessage：μ = H(H(pk)||ctx||msg) 一类准备（Verify/Sign 共用）。 */
    __aicore__ inline void HashPublicKeyAndMessage(AscendC::LocalTensor<uint8_t> seed) {
        KeccakLane state[25];
        uint32_t position = 0;
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(8192)) {
            AscendC::DataCopy(seed, workspaceBytes_[kMldsaFlowSharedSeedOffset], 64);
            AscendC::PipeBarrier<PIPE_ALL>();
        } else if (ArithmeticFlag(2048)) {
            ClearHashInput(tiling_.publicKeyBytes);
            AscendC::DataCopy(hashInputBuf_.Get<uint8_t>(), key_, tiling_.publicKeyBytes);
            AscendC::PipeBarrier<PIPE_ALL>();
            HashLocalPadded(tiling_.publicKeyBytes, seed, 0, 64);
        } else
#endif
        {
            ClearState(state);
            auto block = packedBuf_.Get<uint8_t>();
            // Reuse the 1024-byte packing buffer; both DMA chunks are 32-byte aligned.
            for (int32_t offset = 0; offset < tiling_.publicKeyBytes; offset += 1024) {
                const int32_t bytes =
                    tiling_.publicKeyBytes - offset < 1024 ? tiling_.publicKeyBytes - offset : 1024;
                AscendC::PipeBarrier<PIPE_ALL>();
                AscendC::DataCopy(block, key_[offset], bytes);
                AscendC::PipeBarrier<PIPE_ALL>();
                AbsorbLocal(state, position, block, 0, bytes, kShake256Rate);
            }
            SqueezeLocal(state, position, kShake256Rate, seed, 0, 64);
        }

        ClearState(state);
        position = 0;
        AbsorbLocal(state, position, seed, 0, 64, kShake256Rate);
        Absorb(state, position, 0, kShake256Rate);
        Absorb(state, position, static_cast<uint8_t>(tiling_.contextBytes), kShake256Rate);
        for (int32_t i = 0; i < tiling_.contextBytes; ++i)
            Absorb(state, position, context_.GetValue(i), kShake256Rate);
        for (int32_t i = 0; i < tiling_.messageBytes; ++i)
            Absorb(state, position, message_.GetValue(i), kShake256Rate);
        SqueezeLocal(state, position, kShake256Rate, seed, 64, 64);
    }

    /** HashMuAndW1：由 μ 与 packed w1 挤压挑战种子 / c̃。 */
    __aicore__ inline void HashMuAndW1(AscendC::LocalTensor<uint8_t> seed,
                                       AscendC::LocalTensor<uint8_t> packed,
                                       uint32_t outputOffset) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(2048)) {
            const uint32_t bytes = 64 + tiling_.k * tiling_.w1PackedBytes;
            ClearHashInput(bytes);
            auto input = hashInputBuf_.Get<uint8_t>();
            AscendC::DataCopy(input, seed[64], 64);
            AscendC::DataCopy(input[64], packed, tiling_.k * tiling_.w1PackedBytes);
            AscendC::PipeBarrier<PIPE_ALL>();
            HashLocalPadded(bytes, seed, outputOffset, tiling_.ctildeBytes);
            return;
        }
#endif
        KeccakLane state[25];
        ClearState(state);
        uint32_t position = 0;
        AbsorbLocal(state, position, seed, 64, 64, kShake256Rate);
        AbsorbLocal(state, position, packed, 0, tiling_.k * tiling_.w1PackedBytes, kShake256Rate);
        SqueezeLocal(state, position, kShake256Rate, seed, outputOffset, tiling_.ctildeBytes);
    }

    __aicore__ inline uint8_t RhoByte(uint32_t index) {
        return key_.GetValue(index);
    }

    __aicore__ inline void SampleMatrixPolynomial(AscendC::LocalTensor<int32_t> polynomial,
                                                  uint32_t row,
                                                  uint32_t column) {
        KeccakLane state[25];
        ClearState(state);
        uint32_t position = 0;
        for (uint32_t i = 0; i < 32; ++i)
            Absorb(state, position, RhoByte(i), kShake128Rate);
        Absorb(state, position, static_cast<uint8_t>(column), kShake128Rate);
        Absorb(state, position, static_cast<uint8_t>(row), kShake128Rate);
        FinalizeShake(state, position, kShake128Rate);
        uint32_t count = 0;
        while (count < kPolynomialDegree) {
            KeccakF1600(state);
            for (uint32_t pos = 0; pos + 2 < kShake128Rate && count < kPolynomialDegree; pos += 3) {
                uint32_t value = ExtractByte(state, pos);
                value |= static_cast<uint32_t>(ExtractByte(state, pos + 1)) << 8;
                value |= static_cast<uint32_t>(ExtractByte(state, pos + 2)) << 16;
                value &= 0x7fffffU;
                if (value < static_cast<uint32_t>(kQ))
                    polynomial.SetValue(count++, static_cast<int32_t>(value));
            }
        }
    }

    /** ExpandMatrix：本 AIV 串行展开 Â 矩阵多项式（独立路径默认）。 */
    __aicore__ inline void ExpandMatrix() {
        auto polynomial = dataBuf_.Get<int32_t>();
        for (int32_t row = 0; row < tiling_.k; ++row) {
            for (int32_t column = 0; column < tiling_.l; ++column) {
                SampleMatrixPolynomial(polynomial, row, column);
                AscendC::PipeBarrier<PIPE_ALL>();
                WritePoly(kMldsaFlowMatrixPoly + row * tiling_.l + column, polynomial);
                AscendC::PipeBarrier<PIPE_ALL>();
            }
        }
    }

    /** ExpandMatrixParallel：多 AIV 分工展开矩阵（预阶段 / 非独立调度）。 */
    __aicore__ inline void ExpandMatrixParallel() {
        auto polynomial = dataBuf_.Get<int32_t>();
        const int32_t owner = static_cast<int32_t>(AscendC::GetBlockIdx());
        for (int32_t task = owner; task < tiling_.k * tiling_.l; task += tiling_.coreCount) {
            const int32_t row = task / tiling_.l;
            const int32_t column = task % tiling_.l;
            SampleMatrixPolynomial(polynomial, row, column);
            AscendC::PipeBarrier<PIPE_ALL>();
            WritePoly(kMldsaFlowMatrixPoly + task, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }

    __aicore__ inline bool SparseSign() const {
#ifdef PQC_MLDSA_INDEPENDENT_ONLY
        return tiling_.operation == int(MldsaFlowOperation::SignIndependent) &&
               ArithmeticFlag(16384);
#else
        return false;
#endif
    }
    /** ChallengeProduct：稀疏挑战与多项式乘加（可走 cache / VF）。 */
    __aicore__ inline void ChallengeProduct(AscendC::LocalTensor<int32_t> data,
                                            AscendC::LocalTensor<int32_t> rhs,
                                            AscendC::LocalTensor<int32_t> product) {
#if defined(PQC_MLDSA_INDEPENDENT_ONLY) && defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (SparseSign()) {
            MlDsaSparseProductVF((__ubuf__ int32_t*) product.GetPhyAddr(),
                                 (__ubuf__ int32_t*) data.GetPhyAddr(),
                                 (__ubuf__ uint32_t*) rhs.GetPhyAddr(),
                                 tiling_.tau);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::Muls(data, product, 1, kPolynomialDegree);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        Multiply(product, data, rhs);
        AscendC::Muls(data, product, 1, kPolynomialDegree);
        Inverse(data);
    }
    __aicore__ inline void ChallengeProductFromCache(AscendC::LocalTensor<int32_t> data,
                                                     AscendC::LocalTensor<int32_t> rhs,
                                                     AscendC::LocalTensor<int32_t> product,
                                                     int32_t secretIndex) {
#if PQC_MLDSA_DIRECT_CHALLENGE && defined(PQC_MLDSA_INDEPENDENT_ONLY) && defined(__NPU_ARCH__) &&  \
    __NPU_ARCH__ == 3510
        if (cacheEnabled_ && SparseSign()) {
            auto cache = polyCacheBuf_.Get<int32_t>();
#if PQC_MLDSA_SPARSE_WINDOW
            auto window = sparseWindowBuf_.Get<int32_t>();
            MlDsaSparseWindowInitVF((__ubuf__ int32_t*) window.GetPhyAddr(),
                                    (__ubuf__ int32_t*) cache[secretIndex * 256].GetPhyAddr());
            AscendC::PipeBarrier<PIPE_V>();
            MlDsaSparseWindowProductVF(
                (__ubuf__ int32_t*) data.GetPhyAddr(),
                (__ubuf__ int32_t*) window.GetPhyAddr(),
                (__ubuf__ uint32_t*) cache[kMldsaFlowCpPoly * 256].GetPhyAddr(),
                tiling_.tau);
#else
            MlDsaSparseProductVF((__ubuf__ int32_t*) data.GetPhyAddr(),
                                 (__ubuf__ int32_t*) cache[secretIndex * 256].GetPhyAddr(),
                                 (__ubuf__ uint32_t*) cache[kMldsaFlowCpPoly * 256].GetPhyAddr(),
                                 tiling_.tau);
#endif
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        ReadPoly(data, secretIndex);
        ReadPoly(rhs, kMldsaFlowCpPoly);
        AscendC::PipeBarrier<PIPE_ALL>();
        ChallengeProduct(data, rhs, product);
    }
    __aicore__ inline bool
    SparseResponse(int secretIndex, int accumulatorIndex, int bound, uint32_t mode) {
        auto cache = polyCacheBuf_.Get<int32_t>();
        auto maximum = scratchBuf_.Get<int32_t>();
        DsaSparseResponseVF((__ubuf__ int32_t*) cache[accumulatorIndex * 256].GetPhyAddr(),
                            (__ubuf__ int32_t*) cache[secretIndex * 256].GetPhyAddr(),
                            (__ubuf__ uint32_t*) cache[kMldsaFlowCpPoly * 256].GetPhyAddr(),
                            (__ubuf__ int32_t*) sparseWindowBuf_.Get<int32_t>().GetPhyAddr(),
                            (__ubuf__ int32_t*) maximum.GetPhyAddr(),
                            tiling_.tau,
                            mode);
        AscendC::PipeBarrier<PIPE_ALL>();
        return maximum.GetValue(0) >= bound;
    }
    __aicore__ inline bool ArithmeticFlag(int32_t flag) const {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (tiling_.operation == int(MldsaFlowOperation::SignIndependent) ||
            tiling_.operation == int(MldsaFlowOperation::VerifyIndependent))
            return (tiling_.startAttempt & flag) != 0;
        return flag == 8 || flag == 32 || flag == 128 || flag == 512 || flag == 1024 ||
               flag == 2048 || flag == 4096;
#else
        return false;
#endif
    }

    __aicore__ inline void FlowMul(AscendC::LocalTensor<int32_t> output,
                                   AscendC::LocalTensor<int32_t> left,
                                   AscendC::LocalTensor<int32_t> right,
                                   uint32_t count) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(8)) {
            MlDsaArithmeticVF((__ubuf__ int32_t*) output.GetPhyAddr(),
                              (__ubuf__ int32_t*) left.GetPhyAddr(),
                              (__ubuf__ int32_t*) right.GetPhyAddr(),
                              (__ubuf__ int32_t*) right.GetPhyAddr(),
                              count,
                              0,
                              0);
            return;
        }
#endif
        MlDsaMulModVec(
            output, left, right, termBuf_.Get<int32_t>(), scratchBuf_.Get<int32_t>(), count);
    }

    __aicore__ inline void SplitPolynomial(AscendC::LocalTensor<int32_t> values,
                                           AscendC::LocalTensor<int32_t> low,
                                           AscendC::LocalTensor<int32_t> high) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(128)) {
            MlDsaRoundVF((__ubuf__ int32_t*) values.GetPhyAddr(),
                         (__ubuf__ int32_t*) low.GetPhyAddr(),
                         (__ubuf__ int32_t*) high.GetPhyAddr(),
                         tiling_.gamma2,
                         0);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        for (int32_t i = 0; i < kPolynomialDegree; ++i) {
            int32_t lo = 0, hi = 0;
            Decompose(values.GetValue(i), tiling_.gamma2, lo, hi);
            low.SetValue(i, lo);
            high.SetValue(i, hi);
        }
    }

    __aicore__ inline void ButterflyVector(AscendC::LocalTensor<int32_t> a,
                                           AscendC::LocalTensor<int32_t> b,
                                           AscendC::LocalTensor<int32_t> roots,
                                           uint32_t count) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(32)) {
            MlDsaArithmeticVF((__ubuf__ int32_t*) a.GetPhyAddr(),
                              (__ubuf__ int32_t*) a.GetPhyAddr(),
                              (__ubuf__ int32_t*) b.GetPhyAddr(),
                              (__ubuf__ int32_t*) roots.GetPhyAddr(),
                              count,
                              1,
                              0);
            return;
        }
#endif
        auto temporary = productBuf_.Get<int32_t>();
        auto term = termBuf_.Get<int32_t>();
        auto scratch = scratchBuf_.Get<int32_t>();
        FlowMul(temporary, b, roots, count);
        SubMod(b, a, temporary, scratch, term, kQ, count);
        AddMod(a, a, temporary, scratch, term, kQ, count);
    }

    /** Forward：多项式 NTT（正向）。 */
    __aicore__ inline void Forward(AscendC::LocalTensor<int32_t> values) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(16)) {
            AscendC::PipeBarrier<PIPE_ALL>();
#if PQC_MLDSA_MONT_NTT
#if PQC_MLDSA_MONT_NTT == 2
            MlDsaMontRegisterNttVF((__ubuf__ int32_t*) values.GetPhyAddr(),
                                   (__ubuf__ int32_t*) montRootsBuf_.Get<int32_t>().GetPhyAddr(),
                                   false);
#else
            MlDsaMontNttWideVF((__ubuf__ int32_t*) values.GetPhyAddr(),
                               (__ubuf__ int32_t*) montRootsBuf_.Get<int32_t>().GetPhyAddr(),
                               false);
#endif
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
#endif
#if PQC_MLDSA_REGISTER_NTT && (PQC_MLDSA_REGISTER_NTT_MASK & 1)
            MlDsaRegisterNttVF((__ubuf__ int32_t*) values.GetPhyAddr(),
#else
            MlDsaNttWideVF((__ubuf__ int32_t*) values.GetPhyAddr(),
#endif
                               (__ubuf__ int32_t*) rootsBuf_.Get<int32_t>().GetPhyAddr(),
                               false);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        auto packed = rhsBuf_.Get<int32_t>();
        auto roots = rootsBuf_.Get<int32_t>();
        auto gather = gatherLutBuf_.Get<uint32_t>();
        auto scratch = scratchBuf_.Get<int32_t>();
        auto term = termBuf_.Get<int32_t>();
        AddModulusIfNegative(values, scratch, term, kQ, kPolynomialDegree);
        uint32_t wideStage = 0;
        for (int32_t length = 128; length >= 16; length >>= 1) {
            uint32_t pair = 0;
            for (int32_t start = 0; start < 256; start += 2 * length) {
                ButterflyVector(values[start],
                                values[start + length],
                                roots[kMldsaForwardWideRootOffset +
                                      wideStage * kMldsaSmallStageElements + pair],
                                length);
                pair += static_cast<uint32_t>(length);
            }
            ++wideStage;
        }
        for (uint32_t stage = 0; stage < kMldsaSmallStageCount; ++stage) {
            const uint32_t lutOffset = stage * kMldsaStagePackedElements;
            const uint32_t rootOffset =
                kMldsaForwardSmallRootOffset + stage * kMldsaSmallStageElements;
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::Gather(packed, values, gather[lutOffset], 0U, kMldsaStagePackedElements);
            AscendC::PipeBarrier<PIPE_ALL>();
            ButterflyVector(packed,
                            packed[kMldsaSmallStageElements],
                            roots[rootOffset],
                            kMldsaSmallStageElements);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::Gather(values,
                            packed,
                            gather[kMldsaRestoreLutLocalOffset + lutOffset],
                            0U,
                            kMldsaStagePackedElements);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline void InverseButterflyVector(AscendC::LocalTensor<int32_t> a,
                                                  AscendC::LocalTensor<int32_t> b,
                                                  AscendC::LocalTensor<int32_t> roots,
                                                  uint32_t count) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(32)) {
            MlDsaArithmeticVF((__ubuf__ int32_t*) a.GetPhyAddr(),
                              (__ubuf__ int32_t*) a.GetPhyAddr(),
                              (__ubuf__ int32_t*) b.GetPhyAddr(),
                              (__ubuf__ int32_t*) roots.GetPhyAddr(),
                              count,
                              2,
                              0);
            return;
        }
#endif
        auto temporary = productBuf_.Get<int32_t>();
        auto term = termBuf_.Get<int32_t>();
        auto scratch = scratchBuf_.Get<int32_t>();
        AscendC::Muls(temporary, a, 1, count);
        AddMod(a, temporary, b, scratch, term, kQ, count);
        SubMod(b, temporary, b, scratch, term, kQ, count);
        FlowMul(temporary, b, roots, count);
        AscendC::Muls(b, temporary, 1, count);
    }

    /** Inverse：多项式 INTT（逆变换）。 */
    __aicore__ inline void Inverse(AscendC::LocalTensor<int32_t> values) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(16)) {
            AscendC::PipeBarrier<PIPE_ALL>();
#if PQC_MLDSA_MONT_NTT
#if PQC_MLDSA_MONT_NTT == 2
            MlDsaMontRegisterNttVF((__ubuf__ int32_t*) values.GetPhyAddr(),
                                   (__ubuf__ int32_t*) montRootsBuf_.Get<int32_t>().GetPhyAddr(),
                                   true);
#else
            MlDsaMontNttWideVF((__ubuf__ int32_t*) values.GetPhyAddr(),
                               (__ubuf__ int32_t*) montRootsBuf_.Get<int32_t>().GetPhyAddr(),
                               true);
#endif
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
#endif
#if PQC_MLDSA_REGISTER_NTT && (PQC_MLDSA_REGISTER_NTT_MASK & 2)
            MlDsaRegisterNttVF((__ubuf__ int32_t*) values.GetPhyAddr(),
#else
            MlDsaNttWideVF((__ubuf__ int32_t*) values.GetPhyAddr(),
#endif
                               (__ubuf__ int32_t*) rootsBuf_.Get<int32_t>().GetPhyAddr(),
                               true);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        auto packed = rhsBuf_.Get<int32_t>();
        auto roots = rootsBuf_.Get<int32_t>();
        auto gather = gatherLutBuf_.Get<uint32_t>();
        auto term = termBuf_.Get<int32_t>();
        auto scratch = scratchBuf_.Get<int32_t>();
        for (uint32_t stage = 0; stage < kMldsaSmallStageCount; ++stage) {
            const uint32_t tableStage = kMldsaSmallStageCount - 1 - stage;
            const uint32_t lutOffset = tableStage * kMldsaStagePackedElements;
            const uint32_t rootOffset =
                kMldsaInverseSmallRootOffset + stage * kMldsaSmallStageElements;
            AscendC::Gather(packed, values, gather[lutOffset], 0U, kMldsaStagePackedElements);
            AscendC::PipeBarrier<PIPE_ALL>();
            InverseButterflyVector(packed,
                                   packed[kMldsaSmallStageElements],
                                   roots[rootOffset],
                                   kMldsaSmallStageElements);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::Gather(values,
                            packed,
                            gather[kMldsaRestoreLutLocalOffset + lutOffset],
                            0U,
                            kMldsaStagePackedElements);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        uint32_t wideStage = 0;
        for (int32_t length = 16; length <= 128; length <<= 1) {
            uint32_t pair = 0;
            for (int32_t start = 0; start < 256; start += 2 * length) {
                InverseButterflyVector(values[start],
                                       values[start + length],
                                       roots[kMldsaInverseWideRootOffset +
                                             wideStage * kMldsaSmallStageElements + pair],
                                       length);
                pair += static_cast<uint32_t>(length);
            }
            ++wideStage;
        }
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(8)) {
            MlDsaArithmeticVF((__ubuf__ int32_t*) values.GetPhyAddr(),
                              (__ubuf__ int32_t*) values.GetPhyAddr(),
                              (__ubuf__ int32_t*) values.GetPhyAddr(),
                              (__ubuf__ int32_t*) values.GetPhyAddr(),
                              256,
                              3,
                              kMlDsaInverseDegree);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        MlDsaMulMod(packed, values, kMlDsaInverseDegree, term, scratch, 128);
        MlDsaMulMod(packed[128], values[128], kMlDsaInverseDegree, term, scratch, 128);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::Muls(values, packed, 1, kPolynomialDegree);
    }

    __aicore__ inline void Multiply(AscendC::LocalTensor<int32_t> output,
                                    AscendC::LocalTensor<int32_t> lhs,
                                    AscendC::LocalTensor<int32_t> rhs) {
        FlowMul(output, lhs, rhs, kPolynomialDegree);
    }

    /** SampleChallenge：由种子采样挑战多项式 c。 */
    __aicore__ inline void SampleChallenge(AscendC::LocalTensor<int32_t> polynomial,
                                           AscendC::LocalTensor<uint8_t> challenge,
                                           uint32_t challengeOffset) {

        EnsureSingleTables();
        auto single = singleStateBuf_.Get<uint32_t>();
        if (!(challengeOffset == 256 && ArithmeticFlag(2048) &&
              tiling_.operation == int(MldsaFlowOperation::SignIndependent)))
            DsaChallengeInitVF((__ubuf__ uint32_t*) single.GetPhyAddr(),
                               (__ubuf__ uint32_t*) challenge.GetPhyAddr() + challengeOffset / 4,
                               tiling_.ctildeBytes / 4,
                               (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr());
        AscendC::PipeBarrier<PIPE_ALL>();
        uint32_t signLo = single.GetValue(0), signHi = single.GetValue(1);
        uint32_t squeezePosition = 8, cachedIndex = 0xffffffffU, cachedWord = 0;
        AscendC::Duplicate(polynomial, 0, kPolynomialDegree);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (uint32_t i = kPolynomialDegree - tiling_.tau; i < uint32_t(kPolynomialDegree); ++i) {
            uint32_t index;
            do {
                if (squeezePosition == kShake256Rate) {
                    KeccakSinglePermutation(
                        (__ubuf__ uint32_t*) single.GetPhyAddr(),
                        (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr());
                    AscendC::PipeBarrier<PIPE_ALL>();
                    squeezePosition = 0;
                    cachedIndex = 0xffffffffU;
                }
                uint32_t word = squeezePosition >> 2;
                if (word != cachedIndex) {
                    cachedWord = single.GetValue(word);
                    cachedIndex = word;
                }
                index = (cachedWord >> ((squeezePosition & 3) * 8)) & 255U;
                ++squeezePosition;
            } while (index > i);
            polynomial.SetValue(i, polynomial.GetValue(index));
            polynomial.SetValue(index, (signLo & 1U) ? -1 : 1);
            signLo = (signLo >> 1) | (signHi << 31);
            signHi >>= 1;
        }
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    /** SampleSparseChallenge：稀疏 τ 位置挑战采样。 */
    __aicore__ inline void SampleSparseChallenge(AscendC::LocalTensor<int32_t> polynomial,
                                                 AscendC::LocalTensor<uint8_t> challenge,
                                                 uint32_t challengeOffset) {

        EnsureSingleTables();
        auto single = singleStateBuf_.Get<uint32_t>();
        if (!(challengeOffset == 256 && ArithmeticFlag(2048) &&
              tiling_.operation == int(MldsaFlowOperation::SignIndependent)))
            DsaChallengeInitVF((__ubuf__ uint32_t*) single.GetPhyAddr(),
                               (__ubuf__ uint32_t*) challenge.GetPhyAddr() + challengeOffset / 4,
                               tiling_.ctildeBytes / 4,
                               (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr());
        AscendC::PipeBarrier<PIPE_ALL>();
        uint32_t signLo = single.GetValue(0), signHi = single.GetValue(1);
        uint32_t squeezePosition = 8, cachedIndex = 0xffffffffU, cachedWord = 0;
        auto accepted = hashInputBuf_.Get<uint32_t>();
        AscendC::Duplicate(accepted, 0U, 64);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (uint32_t i = kPolynomialDegree - tiling_.tau; i < uint32_t(kPolynomialDegree); ++i) {
            uint32_t index;
            do {
                if (squeezePosition == kShake256Rate) {
                    KeccakSinglePermutation(
                        (__ubuf__ uint32_t*) single.GetPhyAddr(),
                        (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr());
                    AscendC::PipeBarrier<PIPE_ALL>();
                    squeezePosition = 0;
                    cachedIndex = 0xffffffffU;
                }
                uint32_t word = squeezePosition >> 2;
                if (word != cachedIndex) {
                    cachedWord = single.GetValue(word);
                    cachedIndex = word;
                }
                index = (cachedWord >> ((squeezePosition & 3) * 8)) & 255U;
                ++squeezePosition;
            } while (index > i);
            accepted.SetValue(i - (kPolynomialDegree - tiling_.tau), index);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        auto cache = polyCacheBuf_.Get<uint32_t>();
        DsaBallVectorVF((__ubuf__ uint32_t*) cache[kMldsaFlowCpPoly * 256].GetPhyAddr(),
                        (__ubuf__ uint32_t*) accepted.GetPhyAddr(),
                        tiling_.tau,
                        signLo,
                        signHi);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline bool UnpackZ(int32_t row,
                                   AscendC::LocalTensor<int32_t> polynomial,
                                   AscendC::LocalTensor<uint8_t> packed) {
        AscendC::DataCopy(packed,
                          signature_[tiling_.ctildeBytes + row * tiling_.zPackedBytes],
                          tiling_.zPackedBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(512)) {
            auto maximum = scratchBuf_.Get<int32_t>();
            MlDsaUnpackVF((__ubuf__ int32_t*) polynomial.GetPhyAddr(),
                          (__ubuf__ uint32_t*) packed.GetPhyAddr(),
                          (__ubuf__ int32_t*) maximum.GetPhyAddr(),
                          tiling_.zPackedBytes == 576 ? 18 : 20);
            AscendC::PipeBarrier<PIPE_ALL>();
            return maximum.GetValue(0) >= tiling_.gamma1 - tiling_.beta;
        }
#endif
        bool invalid = false;
        if (tiling_.zPackedBytes == 576) {
            for (int32_t group = 0; group < 64; ++group) {
                const int32_t base = group * 9;
                uint32_t value[4] = {static_cast<uint32_t>(packed.GetValue(base)) |
                                         (static_cast<uint32_t>(packed.GetValue(base + 1)) << 8) |
                                         (static_cast<uint32_t>(packed.GetValue(base + 2)) << 16),
                                     (static_cast<uint32_t>(packed.GetValue(base + 2)) >> 2) |
                                         (static_cast<uint32_t>(packed.GetValue(base + 3)) << 6) |
                                         (static_cast<uint32_t>(packed.GetValue(base + 4)) << 14),
                                     (static_cast<uint32_t>(packed.GetValue(base + 4)) >> 4) |
                                         (static_cast<uint32_t>(packed.GetValue(base + 5)) << 4) |
                                         (static_cast<uint32_t>(packed.GetValue(base + 6)) << 12),
                                     (static_cast<uint32_t>(packed.GetValue(base + 6)) >> 6) |
                                         (static_cast<uint32_t>(packed.GetValue(base + 7)) << 2) |
                                         (static_cast<uint32_t>(packed.GetValue(base + 8)) << 10)};
                for (int32_t i = 0; i < 4; ++i) {
                    const int32_t coefficient =
                        tiling_.gamma1 - static_cast<int32_t>(value[i] & 0x3ffffU);
                    polynomial.SetValue(group * 4 + i, coefficient);
                    if (NormFails(coefficient, tiling_.gamma1 - tiling_.beta))
                        invalid = true;
                }
            }
        } else {
            for (int32_t group = 0; group < 128; ++group) {
                const int32_t base = group * 5;
                uint32_t value0 = packed.GetValue(base);
                value0 |= static_cast<uint32_t>(packed.GetValue(base + 1)) << 8;
                value0 |= static_cast<uint32_t>(packed.GetValue(base + 2)) << 16;
                value0 &= 0xfffffU;
                uint32_t value1 = packed.GetValue(base + 2) >> 4;
                value1 |= static_cast<uint32_t>(packed.GetValue(base + 3)) << 4;
                value1 |= static_cast<uint32_t>(packed.GetValue(base + 4)) << 12;
                const int32_t coefficient0 = tiling_.gamma1 - static_cast<int32_t>(value0);
                const int32_t coefficient1 = tiling_.gamma1 - static_cast<int32_t>(value1);
                polynomial.SetValue(group * 2, coefficient0);
                polynomial.SetValue(group * 2 + 1, coefficient1);
                if (NormFails(coefficient0, tiling_.gamma1 - tiling_.beta) ||
                    NormFails(coefficient1, tiling_.gamma1 - tiling_.beta))
                    invalid = true;
            }
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        return invalid;
    }

    __aicore__ inline void UnpackT1(int32_t row, AscendC::LocalTensor<int32_t> polynomial) {
        const int32_t offset = 32 + row * 320;
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(512)) {
            auto packed = termBuf_.Get<uint8_t>();
            auto maximum = scratchBuf_.Get<int32_t>();
            AscendC::DataCopy(packed, key_[offset], 320);
            AscendC::PipeBarrier<PIPE_ALL>();
            MlDsaUnpackVF((__ubuf__ int32_t*) polynomial.GetPhyAddr(),
                          (__ubuf__ uint32_t*) packed.GetPhyAddr(),
                          (__ubuf__ int32_t*) maximum.GetPhyAddr(),
                          10);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        for (int32_t group = 0; group < 64; ++group) {
            const int32_t base = offset + group * 5;
            const uint32_t b0 = key_.GetValue(base);
            const uint32_t b1 = key_.GetValue(base + 1);
            const uint32_t b2 = key_.GetValue(base + 2);
            const uint32_t b3 = key_.GetValue(base + 3);
            const uint32_t b4 = key_.GetValue(base + 4);
            polynomial.SetValue(group * 4, static_cast<int32_t>((b0 | (b1 << 8)) & 0x3ffU) << 13);
            polynomial.SetValue(group * 4 + 1,
                                static_cast<int32_t>(((b1 >> 2) | (b2 << 6)) & 0x3ffU) << 13);
            polynomial.SetValue(group * 4 + 2,
                                static_cast<int32_t>(((b2 >> 4) | (b3 << 4)) & 0x3ffU) << 13);
            polynomial.SetValue(group * 4 + 3,
                                static_cast<int32_t>(((b3 >> 6) | (b4 << 2)) & 0x3ffU) << 13);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline bool DecodeHints(int32_t row, AscendC::LocalTensor<int32_t> hints) {
        AscendC::Duplicate(hints, 0, kPolynomialDegree);
        AscendC::PipeBarrier<PIPE_ALL>();
        const int32_t hintOffset = tiling_.ctildeBytes + tiling_.l * tiling_.zPackedBytes;
        const uint32_t oldCount =
            row == 0 ? 0U : signature_.GetValue(hintOffset + tiling_.omega + row - 1);
        const uint32_t newCount = signature_.GetValue(hintOffset + tiling_.omega + row);
        if (newCount < oldCount || newCount > static_cast<uint32_t>(tiling_.omega))
            return false;
        uint32_t previous = 0;
        for (uint32_t i = oldCount; i < newCount; ++i) {
            const uint32_t index = signature_.GetValue(hintOffset + i);
            if (i > oldCount && index <= previous)
                return false;
            hints.SetValue(index, 1);
            previous = index;
        }
        if (row == tiling_.k - 1) {
            for (uint32_t i = newCount; i < static_cast<uint32_t>(tiling_.omega); ++i)
                if (signature_.GetValue(hintOffset + i) != 0)
                    return false;
        }
        return true;
    }

    __aicore__ inline void PackW1(int32_t row,
                                  AscendC::LocalTensor<int32_t> polynomial,
                                  AscendC::LocalTensor<uint8_t> packed) {
        const int32_t output = row * tiling_.w1PackedBytes;
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(512)) {
            AscendC::PipeBarrier<PIPE_ALL>();
            MlDsaPackW1VF((__ubuf__ uint32_t*) packed[output].GetPhyAddr(),
                          (__ubuf__ int32_t*) polynomial.GetPhyAddr(),
                          tiling_.w1PackedBytes == 192 ? 6 : 4);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        if (tiling_.w1PackedBytes == 192) {
            for (int32_t group = 0; group < 64; ++group) {
                const uint32_t a0 = polynomial.GetValue(group * 4);
                const uint32_t a1 = polynomial.GetValue(group * 4 + 1);
                const uint32_t a2 = polynomial.GetValue(group * 4 + 2);
                const uint32_t a3 = polynomial.GetValue(group * 4 + 3);
                packed.SetValue(output + group * 3, static_cast<uint8_t>(a0 | (a1 << 6)));
                packed.SetValue(output + group * 3 + 1,
                                static_cast<uint8_t>((a1 >> 2) | (a2 << 4)));
                packed.SetValue(output + group * 3 + 2,
                                static_cast<uint8_t>((a2 >> 4) | (a3 << 2)));
            }
        } else {
            for (int32_t group = 0; group < 128; ++group) {
                packed.SetValue(output + group,
                                static_cast<uint8_t>(polynomial.GetValue(group * 2) |
                                                     (polynomial.GetValue(group * 2 + 1) << 4)));
            }
        }
    }

    /** PrepareSignHashes：Sign 侧 ρ'/K/tr 等哈希准备。 */
    __aicore__ inline void PrepareSignHashes(AscendC::LocalTensor<uint8_t> seed) {
        // Local seed layout follows skDecode: rho || tr || key || mu ||
        // rhoprime || ctilde. Keeping every secret hash input in UB avoids a
        // host-visible cryptographic intermediate.
        for (int32_t i = 0; i < 32; ++i) {
            seed.SetValue(i, key_.GetValue(i));
            seed.SetValue(96 + i, key_.GetValue(32 + i));
        }
        for (int32_t i = 0; i < 64; ++i)
            seed.SetValue(32 + i, key_.GetValue(64 + i));

        KeccakLane state[25];
        ClearState(state);
        uint32_t position = 0;
        AbsorbLocal(state, position, seed, 32, 64, kShake256Rate);
        Absorb(state, position, 0, kShake256Rate);
        Absorb(state, position, static_cast<uint8_t>(tiling_.contextBytes), kShake256Rate);
        for (int32_t i = 0; i < tiling_.contextBytes; ++i)
            Absorb(state, position, context_.GetValue(i), kShake256Rate);
        for (int32_t i = 0; i < tiling_.messageBytes; ++i)
            Absorb(state, position, message_.GetValue(i), kShake256Rate);
        SqueezeLocal(state, position, kShake256Rate, seed, 128, 64);

        ClearState(state);
        position = 0;
        AbsorbLocal(state, position, seed, 96, 32, kShake256Rate);
        for (int32_t i = 0; i < 32; ++i)
            Absorb(state, position, randomness_.GetValue(i), kShake256Rate);
        AbsorbLocal(state, position, seed, 128, 64, kShake256Rate);
        SqueezeLocal(state, position, kShake256Rate, seed, 192, 64);
    }

    __aicore__ inline void HashSignChallenge(AscendC::LocalTensor<uint8_t> seed,
                                             AscendC::LocalTensor<uint8_t> packed) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(2048)) {
            const uint32_t bytes = 64 + tiling_.k * tiling_.w1PackedBytes;
            ClearHashInput(bytes);
            auto input = hashInputBuf_.Get<uint8_t>();
            AscendC::DataCopy(input, seed[128], 64);
            AscendC::DataCopy(input[64], packed, tiling_.k * tiling_.w1PackedBytes);
            AscendC::PipeBarrier<PIPE_ALL>();

            EnsureSingleTables();
            const uint32_t padded = (bytes / kShake256Rate + 1) * kShake256Rate;
            input.SetValue(bytes, 0x1f);
            input.SetValue(padded - 1, input.GetValue(padded - 1) ^ 0x80);
            AscendC::PipeBarrier<PIPE_ALL>();
            DsaChallengeHashVF((__ubuf__ uint32_t*) input.GetPhyAddr(),
                               (__ubuf__ uint32_t*) singleStateBuf_.Get<uint32_t>().GetPhyAddr(),
                               (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr(),
                               (__ubuf__ uint32_t*) seed.GetPhyAddr() + 64,
                               padded / 4,
                               tiling_.ctildeBytes / 4,
                               kShake256Rate / 4);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        KeccakLane state[25];
        ClearState(state);
        uint32_t position = 0;
        AbsorbLocal(state, position, seed, 128, 64, kShake256Rate);
        AbsorbLocal(state, position, packed, 0, tiling_.k * tiling_.w1PackedBytes, kShake256Rate);
        SqueezeLocal(state, position, kShake256Rate, seed, 256, tiling_.ctildeBytes);
    }

    __aicore__ inline void UnpackEta(int32_t packedOffset,
                                     AscendC::LocalTensor<int32_t> polynomial) {
#if PQC_MLDSA_VECTOR_IO && defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        {
            auto stage = hashInputBuf_.Get<uint8_t>();
            AscendC::Duplicate(
                stage.ReinterpretCast<uint32_t>(), 0U, tiling_.etaPackedBytes / 4 + 8);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(stage, key_[packedOffset], tiling_.etaPackedBytes);
            AscendC::PipeBarrier<PIPE_ALL>();
            MlDsaSecretUnpackVF((__ubuf__ int32_t*) polynomial.GetPhyAddr(),
                                (__ubuf__ uint32_t*) stage.GetPhyAddr(),
                                tiling_.eta == 2 ? 3 : 4,
                                tiling_.eta);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        if (tiling_.eta == 2) {
            for (int32_t coefficient = 0; coefficient < kPolynomialDegree; ++coefficient) {
                const uint32_t bit = static_cast<uint32_t>(coefficient * 3);
                const uint32_t byte = bit >> 3;
                const uint32_t shift = bit & 7U;
                uint32_t value = key_.GetValue(packedOffset + byte) >> shift;
                if (shift > 5U)
                    value |= static_cast<uint32_t>(key_.GetValue(packedOffset + byte + 1))
                             << (8U - shift);
                polynomial.SetValue(coefficient, 2 - static_cast<int32_t>(value & 7U));
            }
        } else {
            for (int32_t coefficient = 0; coefficient < kPolynomialDegree; coefficient += 2) {
                const uint32_t value = key_.GetValue(packedOffset + coefficient / 2);
                polynomial.SetValue(coefficient, 4 - static_cast<int32_t>(value & 0x0fU));
                polynomial.SetValue(coefficient + 1,
                                    4 - static_cast<int32_t>((value >> 4) & 0x0fU));
            }
        }
    }

    __aicore__ inline void UnpackT0(int32_t row, AscendC::LocalTensor<int32_t> polynomial) {
        const int32_t packedOffset =
            128 + (tiling_.l + tiling_.k) * tiling_.etaPackedBytes + row * 416;
#if PQC_MLDSA_VECTOR_IO && defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        {
            auto stage = hashInputBuf_.Get<uint8_t>();
            AscendC::Duplicate(stage.ReinterpretCast<uint32_t>(), 0U, 112);
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(stage, key_[packedOffset], 416);
            AscendC::PipeBarrier<PIPE_ALL>();
            MlDsaSecretUnpackVF((__ubuf__ int32_t*) polynomial.GetPhyAddr(),
                                (__ubuf__ uint32_t*) stage.GetPhyAddr(),
                                13,
                                4096);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        for (int32_t coefficient = 0; coefficient < kPolynomialDegree; ++coefficient) {
            const uint32_t bit = static_cast<uint32_t>(coefficient * 13);
            const uint32_t byte = bit >> 3;
            const uint32_t shift = bit & 7U;
            uint32_t word = key_.GetValue(packedOffset + byte);
            word |= static_cast<uint32_t>(key_.GetValue(packedOffset + byte + 1)) << 8;
            if (shift > 3U)
                word |= static_cast<uint32_t>(key_.GetValue(packedOffset + byte + 2)) << 16;
            const int32_t value = 4096 - static_cast<int32_t>((word >> shift) & 0x1fffU);
            polynomial.SetValue(coefficient, value);
        }
    }

    /** LoadSignSecrets：解包 s1/s2/t0 等到工作区。 */
    __aicore__ inline void LoadSignSecrets() {
        auto polynomial = dataBuf_.Get<int32_t>();
        for (int32_t row = 0; row < tiling_.l; ++row) {
            UnpackEta(128 + row * tiling_.etaPackedBytes, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
            if (!SparseSign())
                Forward(polynomial);
            WritePoly(kMldsaFlowS1Poly + row, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        const int32_t s2Offset = 128 + tiling_.l * tiling_.etaPackedBytes;
        for (int32_t row = 0; row < tiling_.k; ++row) {
            UnpackEta(s2Offset + row * tiling_.etaPackedBytes, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
            if (!SparseSign())
                Forward(polynomial);
            WritePoly(kMldsaFlowS2Poly + row, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
            UnpackT0(row, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
            if (!SparseSign())
                Forward(polynomial);
            WritePoly(kMldsaFlowT0Poly + row, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }

    __aicore__ inline void PrepareSignSecretTask(int32_t task,
                                                 AscendC::LocalTensor<int32_t> polynomial) {
        if (task < tiling_.l) {
            UnpackEta(128 + task * tiling_.etaPackedBytes, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
            Forward(polynomial);
            WritePoly(kMldsaFlowS1Poly + task, polynomial);
        } else if (task < tiling_.l + tiling_.k) {
            const int32_t row = task - tiling_.l;
            const int32_t s2Offset = 128 + tiling_.l * tiling_.etaPackedBytes;
            UnpackEta(s2Offset + row * tiling_.etaPackedBytes, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
            Forward(polynomial);
            WritePoly(kMldsaFlowS2Poly + row, polynomial);
        } else {
            const int32_t row = task - tiling_.l - tiling_.k;
            UnpackT0(row, polynomial);
            AscendC::PipeBarrier<PIPE_ALL>();
            Forward(polynomial);
            WritePoly(kMldsaFlowT0Poly + row, polynomial);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    /** PrepareSignParallel：多 AIV 协作的 Sign 预处理。 */
    __aicore__ inline void PrepareSignParallel() {
        auto polynomial = dataBuf_.Get<int32_t>();
        auto seed = seedBuf_.Get<uint8_t>();
        const int32_t owner = static_cast<int32_t>(AscendC::GetBlockIdx());
        const int32_t workers = tiling_.coreCount;
        const int64_t wholeStart = SignProfileStart();
        const int32_t matrixTasks = tiling_.k * tiling_.l;
        const int32_t secretTasks = tiling_.l + 2 * tiling_.k;
        const int32_t prepareTasks = matrixTasks + secretTasks + 1;
        for (int32_t task = owner; task < prepareTasks; task += workers) {
            const int64_t taskStart = SignProfileStart();
            if (task < matrixTasks) {
                const int32_t row = task / tiling_.l;
                const int32_t column = task % tiling_.l;
                SampleMatrixPolynomial(polynomial, row, column);
                AscendC::PipeBarrier<PIPE_ALL>();
                WritePoly(kMldsaFlowMatrixPoly + task, polynomial);
                AscendC::PipeBarrier<PIPE_ALL>();
                if (tiling_.profile != 0)
                    status_.SetValue(
                        16 + owner,
                        status_.GetValue(16 + owner) +
                            static_cast<int32_t>(AscendC::GetSystemCycle() - taskStart));
            } else if (task < matrixTasks + secretTasks) {
                PrepareSignSecretTask(task - matrixTasks, polynomial);
                if (tiling_.profile != 0)
                    status_.SetValue(
                        32 + owner,
                        status_.GetValue(32 + owner) +
                            static_cast<int32_t>(AscendC::GetSystemCycle() - taskStart));
            } else {
                PrepareSignHashes(seed);
                AscendC::PipeBarrier<PIPE_ALL>();
                AscendC::DataCopy(workspaceBytes_[kMldsaFlowSharedSeedOffset], seed, 256);
                AscendC::PipeBarrier<PIPE_ALL>();
                if (tiling_.profile != 0)
                    status_.SetValue(
                        48 + owner,
                        status_.GetValue(48 + owner) +
                            static_cast<int32_t>(AscendC::GetSystemCycle() - taskStart));
            }
        }
        if (tiling_.profile != 0) {
            status_.SetValue(64 + owner,
                             static_cast<int32_t>(AscendC::GetSystemCycle() - wholeStart));
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }

    /** SampleY：采样掩码向量 y（按 nonce）。 */
    __aicore__ inline void SampleY(uint16_t nonce,
                                   AscendC::LocalTensor<int32_t> polynomial,
                                   AscendC::LocalTensor<uint8_t> seed,
                                   AscendC::LocalTensor<uint8_t> packed) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(2048)) {
            ClearHashInput(66);
            auto input = hashInputBuf_.Get<uint8_t>();
            AscendC::DataCopy(input, seed[192], 64);
            AscendC::PipeBarrier<PIPE_ALL>();
            input.ReinterpretCast<uint16_t>().SetValue(32, nonce);
            HashLocalPadded(66, packed, 0, tiling_.zPackedBytes);
        } else
#endif
        {
            KeccakLane state[25];
            ClearState(state);
            uint32_t position = 0;
            AbsorbLocal(state, position, seed, 192, 64, kShake256Rate);
            Absorb(state, position, static_cast<uint8_t>(nonce), kShake256Rate);
            Absorb(state, position, static_cast<uint8_t>(nonce >> 8), kShake256Rate);
            SqueezeLocal(state, position, kShake256Rate, packed, 0, tiling_.zPackedBytes);
        }
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (ArithmeticFlag(512)) {
            auto maximum = scratchBuf_.Get<int32_t>();
            AscendC::PipeBarrier<PIPE_ALL>();
            MlDsaUnpackVF((__ubuf__ int32_t*) polynomial.GetPhyAddr(),
                          (__ubuf__ uint32_t*) packed.GetPhyAddr(),
                          (__ubuf__ int32_t*) maximum.GetPhyAddr(),
                          tiling_.zPackedBytes == 576 ? 18 : 20);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
#endif
        if (tiling_.zPackedBytes == 576) {
            for (int32_t group = 0; group < 64; ++group) {
                const int32_t base = group * 9;
                uint32_t value0 = packed.GetValue(base);
                value0 |= static_cast<uint32_t>(packed.GetValue(base + 1)) << 8;
                value0 |= static_cast<uint32_t>(packed.GetValue(base + 2)) << 16;
                value0 &= 0x3ffffU;
                uint32_t value1 = packed.GetValue(base + 2) >> 2;
                value1 |= static_cast<uint32_t>(packed.GetValue(base + 3)) << 6;
                value1 |= static_cast<uint32_t>(packed.GetValue(base + 4)) << 14;
                value1 &= 0x3ffffU;
                uint32_t value2 = packed.GetValue(base + 4) >> 4;
                value2 |= static_cast<uint32_t>(packed.GetValue(base + 5)) << 4;
                value2 |= static_cast<uint32_t>(packed.GetValue(base + 6)) << 12;
                value2 &= 0x3ffffU;
                uint32_t value3 = packed.GetValue(base + 6) >> 6;
                value3 |= static_cast<uint32_t>(packed.GetValue(base + 7)) << 2;
                value3 |= static_cast<uint32_t>(packed.GetValue(base + 8)) << 10;
                value3 &= 0x3ffffU;
                polynomial.SetValue(group * 4, tiling_.gamma1 - static_cast<int32_t>(value0));
                polynomial.SetValue(group * 4 + 1, tiling_.gamma1 - static_cast<int32_t>(value1));
                polynomial.SetValue(group * 4 + 2, tiling_.gamma1 - static_cast<int32_t>(value2));
                polynomial.SetValue(group * 4 + 3, tiling_.gamma1 - static_cast<int32_t>(value3));
            }
        } else {
            for (int32_t group = 0; group < 128; ++group) {
                const int32_t base = group * 5;
                uint32_t value0 = packed.GetValue(base);
                value0 |= static_cast<uint32_t>(packed.GetValue(base + 1)) << 8;
                value0 |= static_cast<uint32_t>(packed.GetValue(base + 2)) << 16;
                value0 &= 0xfffffU;
                uint32_t value1 = packed.GetValue(base + 2) >> 4;
                value1 |= static_cast<uint32_t>(packed.GetValue(base + 3)) << 4;
                value1 |= static_cast<uint32_t>(packed.GetValue(base + 4)) << 12;
                polynomial.SetValue(group * 2, tiling_.gamma1 - static_cast<int32_t>(value0));
                polynomial.SetValue(group * 2 + 1, tiling_.gamma1 - static_cast<int32_t>(value1));
            }
        }
    }

    __aicore__ inline bool MakeHint(int32_t low, int32_t high) {
        return low > tiling_.gamma2 || low < -tiling_.gamma2 ||
               (low == -tiling_.gamma2 && high != 0);
    }

    __aicore__ inline void PackZ(int32_t row,
                                 AscendC::LocalTensor<int32_t> polynomial,
                                 AscendC::LocalTensor<uint8_t> packed) {
#if PQC_MLDSA_VECTOR_IO && defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        MlDsaPackZVF((__ubuf__ uint32_t*) packed.GetPhyAddr(),
                     (__ubuf__ int32_t*) polynomial.GetPhyAddr(),
                     tiling_.zPackedBytes == 576 ? 18 : 20,
                     tiling_.gamma1);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(signature_[tiling_.ctildeBytes + row * tiling_.zPackedBytes],
                          packed,
                          tiling_.zPackedBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
        return;
#endif
        if (tiling_.zPackedBytes == 576) {
            for (int32_t group = 0; group < 64; ++group) {
                const uint32_t t0 =
                    static_cast<uint32_t>(tiling_.gamma1 - polynomial.GetValue(group * 4));
                const uint32_t t1 =
                    static_cast<uint32_t>(tiling_.gamma1 - polynomial.GetValue(group * 4 + 1));
                const uint32_t t2 =
                    static_cast<uint32_t>(tiling_.gamma1 - polynomial.GetValue(group * 4 + 2));
                const uint32_t t3 =
                    static_cast<uint32_t>(tiling_.gamma1 - polynomial.GetValue(group * 4 + 3));
                const int32_t base = group * 9;
                packed.SetValue(base, static_cast<uint8_t>(t0));
                packed.SetValue(base + 1, static_cast<uint8_t>(t0 >> 8));
                packed.SetValue(base + 2, static_cast<uint8_t>((t0 >> 16) | (t1 << 2)));
                packed.SetValue(base + 3, static_cast<uint8_t>(t1 >> 6));
                packed.SetValue(base + 4, static_cast<uint8_t>((t1 >> 14) | (t2 << 4)));
                packed.SetValue(base + 5, static_cast<uint8_t>(t2 >> 4));
                packed.SetValue(base + 6, static_cast<uint8_t>((t2 >> 12) | (t3 << 6)));
                packed.SetValue(base + 7, static_cast<uint8_t>(t3 >> 2));
                packed.SetValue(base + 8, static_cast<uint8_t>(t3 >> 10));
            }
        } else {
            for (int32_t group = 0; group < 128; ++group) {
                const uint32_t t0 =
                    static_cast<uint32_t>(tiling_.gamma1 - polynomial.GetValue(group * 2));
                const uint32_t t1 =
                    static_cast<uint32_t>(tiling_.gamma1 - polynomial.GetValue(group * 2 + 1));
                const int32_t base = group * 5;
                packed.SetValue(base, static_cast<uint8_t>(t0));
                packed.SetValue(base + 1, static_cast<uint8_t>(t0 >> 8));
                packed.SetValue(base + 2, static_cast<uint8_t>((t0 >> 16) | (t1 << 4)));
                packed.SetValue(base + 3, static_cast<uint8_t>(t1 >> 4));
                packed.SetValue(base + 4, static_cast<uint8_t>(t1 >> 12));
            }
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(signature_[tiling_.ctildeBytes + row * tiling_.zPackedBytes],
                          packed,
                          tiling_.zPackedBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline bool PackSign(AscendC::LocalTensor<uint8_t> seed,
                                    AscendC::LocalTensor<uint8_t> packed,
                                    AscendC::LocalTensor<int32_t> data,
                                    AscendC::LocalTensor<int32_t> rhs) {
        int32_t hintCount = 0;
        bool vectorHints = false;
#if PQC_MLDSA_VECTOR_IO && defined(PQC_MLDSA_INDEPENDENT_ONLY) && defined(__NPU_ARCH__) &&         \
    __NPU_ARCH__ == 3510
        if (cacheEnabled_) {
            auto cache = polyCacheBuf_.Get<int32_t>();
            MlDsaHintCompactVF((__ubuf__ uint32_t*) hintCompactBuf_.Get<uint32_t>().GetPhyAddr(),
                               (__ubuf__ int32_t*) cache[kMldsaFlowW0Poly * 256].GetPhyAddr(),
                               (__ubuf__ int32_t*) cache[kMldsaFlowW1Poly * 256].GetPhyAddr(),
                               tiling_.k,
                               tiling_.gamma2,
                               tiling_.omega);
            AscendC::PipeBarrier<PIPE_ALL>();
            hintCount = hintCompactBuf_.Get<uint32_t>().GetValue(128 + (tiling_.k - 1) * 8);
            vectorHints = true;
        }
#endif
        if (!vectorHints)
            for (int32_t row = 0; row < tiling_.k; ++row) {
                ReadPoly(data, kMldsaFlowW0Poly + row);
                ReadPoly(rhs, kMldsaFlowW1Poly + row);
                AscendC::PipeBarrier<PIPE_ALL>();
                for (int32_t i = 0; i < kPolynomialDegree; ++i)
                    if (MakeHint(data.GetValue(i), rhs.GetValue(i)))
                        ++hintCount;
            }
        if (hintCount > tiling_.omega)
            return false;

        const int32_t challengeCopyBytes = ((tiling_.ctildeBytes + 31) / 32) * 32;
        for (int32_t i = tiling_.ctildeBytes; i < challengeCopyBytes; ++i)
            seed.SetValue(256 + i, 0);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(signature_, seed[256], challengeCopyBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int32_t row = 0; row < tiling_.l; ++row) {
            ReadPoly(data, kMldsaFlowYPoly + row);
            AscendC::PipeBarrier<PIPE_ALL>();
            PackZ(row, data, packed);
        }
        AscendC::Duplicate(packed.ReinterpretCast<uint32_t>(), 0U, 24);
        AscendC::PipeBarrier<PIPE_ALL>();
        int32_t output = 0;
#if PQC_MLDSA_VECTOR_IO
        if (vectorHints) {
            for (int32_t i = 0; i < hintCount; ++i)
                packed.SetValue(i, uint8_t(hintCompactBuf_.Get<uint32_t>().GetValue(i)));
            for (int32_t row = 0; row < tiling_.k; ++row)
                packed.SetValue(tiling_.omega + row,
                                uint8_t(hintCompactBuf_.Get<uint32_t>().GetValue(128 + row * 8)));
        } else
#endif
            for (int32_t row = 0; row < tiling_.k; ++row) {
                ReadPoly(data, kMldsaFlowW0Poly + row);
                ReadPoly(rhs, kMldsaFlowW1Poly + row);
                AscendC::PipeBarrier<PIPE_ALL>();
                for (int32_t i = 0; i < kPolynomialDegree; ++i) {
                    if (MakeHint(data.GetValue(i), rhs.GetValue(i)))
                        packed.SetValue(output++, static_cast<uint8_t>(i));
                }
                packed.SetValue(tiling_.omega + row, static_cast<uint8_t>(output));
            }
        // The backing allocation includes aligned padding for every parameter
        // set; only signatureBytes are copied back to the caller.
        AscendC::PipeBarrier<PIPE_ALL>();
        const int32_t hintOffset = tiling_.ctildeBytes + tiling_.l * tiling_.zPackedBytes;
        const int32_t hintCopyBytes = ((tiling_.omega + tiling_.k + 31) / 32) * 32;
        AscendC::DataCopy(signature_[hintOffset], packed, hintCopyBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
        return true;
    }

    /** PublishStatus：向 status GM 写结果码与尝试次数。 */
    __aicore__ inline void PublishStatus(int32_t result, int32_t attempts) {
        if (tiling_.profile != 0) {
            status_.SetValue(0, result);
            status_.SetValue(1, attempts);
            AscendC::PipeBarrier<PIPE_ALL>();
            return;
        }
        auto values = packedBuf_.Get<int32_t>();
        AscendC::Duplicate(values, 0, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        values.SetValue(0, result);
        values.SetValue(1, attempts);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(status_, values, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline int64_t SignProfileStart() const {
        return tiling_.profile != 0 ? AscendC::GetSystemCycle() : 0;
    }

    __aicore__ inline void AccumulateSignProfile(int32_t& accumulator, int64_t startCycle) {
        if (tiling_.profile == 0)
            return;
        if (AscendC::GetBlockIdx() == 0)
            accumulator += static_cast<int32_t>(AscendC::GetSystemCycle() - startCycle);
        // Profiling must not let the non-owner AIVs start the next stage while
        // AIV0 is still recording this stage's cycle count.  Accumulation stays
        // local until the successful/terminal exit, where one aligned MTE copy
        // publishes every counter.  This avoids unreliable scalar GM stores on
        // C310.  The extra barrier exists only when tiling.profile != 0.
        SignTeamBarrier();
    }

    __aicore__ inline void FinishSignProfile(int64_t startCycle,
                                             int32_t result,
                                             int32_t attempts,
                                             int32_t expandMaskCycles,
                                             int32_t matrixCycles,
                                             int32_t challengeCycles,
                                             int32_t responseCycles,
                                             int32_t hintCycles,
                                             int32_t packCycles) {
        if (tiling_.profile == 0 || AscendC::GetBlockIdx() != 0)
            return;
        auto values = packedBuf_.Get<int32_t>();
        AscendC::Duplicate(values, 0, 16);
        values.SetValue(0, result);
        values.SetValue(1, attempts);
        values.SetValue(2, static_cast<int32_t>(AscendC::GetSystemCycle() - startCycle));
        values.SetValue(3, expandMaskCycles);
        values.SetValue(4, matrixCycles);
        values.SetValue(5, challengeCycles);
        values.SetValue(6, responseCycles);
        values.SetValue(7, hintCycles);
        values.SetValue(8, packCycles);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(status_, values, 16);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline int32_t SignWorkerCount() const {
        return tiling_.coreCount < kMldsaFlowMaximumSignWorkers ? tiling_.coreCount
                                                                : kMldsaFlowMaximumSignWorkers;
    }

    __aicore__ inline void SignTeamBarrier() {
        // Each AIV owns one 32-byte slot. A peer may already be in the next
        // round when we poll, so compare every epoch with >=, never a sum or
        // an exact first-round total. Workspace is cleared before each launch.
        const int32_t workers = SignWorkerCount();
        const int32_t owner = static_cast<int32_t>(AscendC::GetBlockIdx());
        const int32_t epoch = ++signBarrierEpoch_;
        auto sync = workspace_[kMldsaFlowSyncOffset / static_cast<int32_t>(sizeof(int32_t))];
        auto values = packedBuf_.Get<int32_t>();
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::Duplicate(values, 0, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        values.SetValue(0, epoch);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(sync[owner * 8], values, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        while (true) {
            AscendC::DataCopy(values, sync, workers * 8);
            AscendC::PipeBarrier<PIPE_ALL>();
            bool ready = true;
            for (int32_t peer = 0; peer < workers; ++peer) {
                if (values.GetValue(peer * 8) < epoch) {
                    ready = false;
                    break;
                }
            }
            if (ready)
                break;
        }
    }

    __aicore__ inline void PublishSignFlag(int32_t task, int32_t value) {
        auto values = packedBuf_.Get<int32_t>();
        AscendC::Duplicate(values, 0, 8);
        values.SetValue(0, value);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(
            workspace_[(kMldsaFlowFlagOffset + task * 32) / static_cast<int32_t>(sizeof(int32_t))],
            values,
            8);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline void LoadSignFlags(int32_t taskCount) {
        auto values = packedBuf_.Get<int32_t>();
        AscendC::DataCopy(values,
                          workspace_[kMldsaFlowFlagOffset / static_cast<int32_t>(sizeof(int32_t))],
                          taskCount * 8);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline int32_t LoadedSignFlag(int32_t task) {
        return packedBuf_.Get<int32_t>().GetValue(task * 8);
    }

    __aicore__ inline void PublishSignControl(int32_t value) {
        auto values = packedBuf_.Get<int32_t>();
        AscendC::Duplicate(values, 0, 8);
        values.SetValue(0, value);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(
            workspace_[kMldsaFlowControlOffset / static_cast<int32_t>(sizeof(int32_t))], values, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline int32_t ReadSignControl() {
        auto values = packedBuf_.Get<int32_t>();
        AscendC::DataCopy(
            values, workspace_[kMldsaFlowControlOffset / static_cast<int32_t>(sizeof(int32_t))], 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        return values.GetValue(0);
    }

    /** SignSyncProbe：模拟器专用同步探针（maxAttempts<0）；勿当吞吐路径。 */
    __aicore__ inline void SignSyncProbe() {
        const int32_t owner = static_cast<int32_t>(AscendC::GetBlockIdx());
        const int32_t workers = SignWorkerCount();
        PublishSignFlag(owner, owner + 1);
        SignTeamBarrier();

        if (owner == 0) {
            int32_t sum = 0;
            LoadSignFlags(workers);
            for (int32_t task = 0; task < workers; ++task)
                sum += LoadedSignFlag(task);
            PublishSignControl(sum == (workers * (workers + 1)) / 2 ? 0 : -2);
        }
        SignTeamBarrier();
        const int32_t result = ReadSignControl();
        SignTeamBarrier();
        if (owner == 0)
            PublishStatus(result, workers);
        SignTeamBarrier();
    }

    __aicore__ inline void
    ComputeSignYTask(int32_t column, uint16_t kappa, AscendC::LocalTensor<uint8_t> seed) {
        auto data = dataBuf_.Get<int32_t>();
        auto packed = packedBuf_.Get<uint8_t>();
        SampleY(static_cast<uint16_t>(kappa + column), data, seed, packed);
        AscendC::PipeBarrier<PIPE_ALL>();
        WritePoly(kMldsaFlowYPoly + column, data);
        AscendC::PipeBarrier<PIPE_ALL>();
        Forward(data);
        WritePoly(kMldsaFlowYHatPoly + column, data);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline void ComputeSignMatrixRow(int32_t row) {
        auto data = dataBuf_.Get<int32_t>();
        auto rhs = rhsBuf_.Get<int32_t>();
        auto accumulator = accumulatorBuf_.Get<int32_t>();
        auto product = productBuf_.Get<int32_t>();
        auto scratch = scratchBuf_.Get<int32_t>();
        auto term = termBuf_.Get<int32_t>();
        auto packed = packedBuf_.Get<uint8_t>();

        AscendC::Duplicate(accumulator, 0, kPolynomialDegree);
        for (int32_t column = 0; column < tiling_.l; ++column) {
            ReadPoly(data, kMldsaFlowMatrixPoly + row * tiling_.l + column);
            ReadPoly(rhs, kMldsaFlowYHatPoly + column);
            AscendC::PipeBarrier<PIPE_ALL>();
            Multiply(product, data, rhs);
            AddMod(accumulator, accumulator, product, scratch, term, kQ, kPolynomialDegree);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        Inverse(accumulator);
        CanonicalizeSigned(accumulator, scratch, term, kQ, kPolynomialDegree);
        AscendC::PipeBarrier<PIPE_ALL>();
        SplitPolynomial(accumulator, data, rhs);
        AscendC::PipeBarrier<PIPE_ALL>();
        WritePoly(kMldsaFlowW0Poly + row, data);
        WritePoly(kMldsaFlowW1Poly + row, rhs);
        AscendC::PipeBarrier<PIPE_ALL>();
        PackW1(row, rhs, packed);
        AscendC::PipeBarrier<PIPE_ALL>();
        AscendC::DataCopy(workspaceBytes_[kMldsaFlowPackedW1Offset + row * tiling_.w1PackedBytes],
                          packed[row * tiling_.w1PackedBytes],
                          tiling_.w1PackedBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    __aicore__ inline void ComputeSignResponseTask(int32_t task) {
        auto data = dataBuf_.Get<int32_t>();
        auto rhs = rhsBuf_.Get<int32_t>();
        auto accumulator = accumulatorBuf_.Get<int32_t>();
        auto product = productBuf_.Get<int32_t>();
        const bool isS1 = task < tiling_.l;
        const bool isS2 = !isS1 && task < tiling_.l + tiling_.k;
        const int32_t row = isS1 ? task : (isS2 ? task - tiling_.l : task - tiling_.l - tiling_.k);
        const int32_t source = isS1   ? kMldsaFlowS1Poly + row
                               : isS2 ? kMldsaFlowS2Poly + row
                                      : kMldsaFlowT0Poly + row;
        ReadPoly(data, source);
        ReadPoly(rhs, kMldsaFlowCpPoly);
        AscendC::PipeBarrier<PIPE_ALL>();
        Multiply(product, data, rhs);
        AscendC::Muls(data, product, 1, kPolynomialDegree);
        Inverse(data);
        AscendC::PipeBarrier<PIPE_ALL>();

        bool invalid = false;
        if (isS1) {
            ReadPoly(accumulator, kMldsaFlowYPoly + row);
            AscendC::PipeBarrier<PIPE_ALL>();
            for (int32_t i = 0; i < kPolynomialDegree; ++i) {
                const int32_t value =
                    ReduceSigned(accumulator.GetValue(i) + ReduceSigned(data.GetValue(i)));
                accumulator.SetValue(i, value);
                if (NormFails(value, tiling_.gamma1 - tiling_.beta))
                    invalid = true;
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            WritePoly(kMldsaFlowYPoly + row, accumulator);
        } else if (isS2) {
            ReadPoly(accumulator, kMldsaFlowW0Poly + row);
            AscendC::PipeBarrier<PIPE_ALL>();
            for (int32_t i = 0; i < kPolynomialDegree; ++i) {
                const int32_t value =
                    ReduceSigned(accumulator.GetValue(i) - ReduceSigned(data.GetValue(i)));
                accumulator.SetValue(i, value);
                if (NormFails(value, tiling_.gamma2 - tiling_.beta))
                    invalid = true;
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            WritePoly(kMldsaFlowW0Poly + row, accumulator);
        } else {
            for (int32_t i = 0; i < kPolynomialDegree; ++i) {
                const int32_t value = ReduceSigned(data.GetValue(i));
                data.SetValue(i, value);
                if (NormFails(value, tiling_.gamma2))
                    invalid = true;
            }
            AscendC::PipeBarrier<PIPE_ALL>();
            WritePoly(kMldsaFlowCt0Poly + row, data);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        PublishSignFlag(task, invalid ? 1 : 0);
    }

    __aicore__ inline void ComputeSignHintRow(int32_t row) {
        auto low = accumulatorBuf_.Get<int32_t>();
        auto correction = dataBuf_.Get<int32_t>();
        auto high = rhsBuf_.Get<int32_t>();
        ReadPoly(low, kMldsaFlowW0Poly + row);
        ReadPoly(correction, kMldsaFlowCt0Poly + row);
        ReadPoly(high, kMldsaFlowW1Poly + row);
        AscendC::PipeBarrier<PIPE_ALL>();
        int32_t hintCount = 0;
        for (int32_t i = 0; i < kPolynomialDegree; ++i) {
            const int32_t value = ReduceSigned(low.GetValue(i) + correction.GetValue(i));
            low.SetValue(i, value);
            const int32_t hint = MakeHint(value, high.GetValue(i)) ? 1 : 0;
            correction.SetValue(i, hint);
            hintCount += hint;
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        WritePoly(kMldsaFlowW0Poly + row, low);
        WritePoly(kMldsaFlowCt0Poly + row, correction);
        AscendC::PipeBarrier<PIPE_ALL>();
        PublishSignFlag(row, hintCount);
    }

    __aicore__ inline void PackSignHintsParallelResult() {
        auto hints = dataBuf_.Get<int32_t>();
        auto packed = packedBuf_.Get<uint8_t>();
        for (int32_t i = 0; i < 96; ++i)
            packed.SetValue(i, 0);
        int32_t output = 0;
        for (int32_t row = 0; row < tiling_.k; ++row) {
            ReadPoly(hints, kMldsaFlowCt0Poly + row);
            AscendC::PipeBarrier<PIPE_ALL>();
            for (int32_t i = 0; i < kPolynomialDegree; ++i)
                if (hints.GetValue(i) != 0)
                    packed.SetValue(output++, static_cast<uint8_t>(i));
            packed.SetValue(tiling_.omega + row, static_cast<uint8_t>(output));
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        const int32_t hintOffset = tiling_.ctildeBytes + tiling_.l * tiling_.zPackedBytes;
        const int32_t hintCopyBytes = ((tiling_.omega + tiling_.k + 31) / 32) * 32;
        AscendC::DataCopy(signature_[hintOffset], packed, hintCopyBytes);
        AscendC::PipeBarrier<PIPE_ALL>();
    }

    /** ParallelSign：多 AIV 协作 Sign（非 independent_batch 主路径）。 */
    __aicore__ inline void ParallelSign() {
        const int32_t owner = static_cast<int32_t>(AscendC::GetBlockIdx());
        const int32_t workers = SignWorkerCount();
        const int64_t wholeStart = SignProfileStart();
        int32_t expandMaskCycles = 0;
        int32_t matrixCycles = 0;
        int32_t challengeCycles = 0;
        int32_t responseCycles = 0;
        int32_t hintCycles = 0;
        int32_t packCycles = 0;
        auto seed = seedBuf_.Get<uint8_t>();
        auto packed = packedBuf_.Get<uint8_t>();
        auto data = dataBuf_.Get<int32_t>();
        AscendC::DataCopy(seed, workspaceBytes_[kMldsaFlowSharedSeedOffset], 256);
        AscendC::PipeBarrier<PIPE_ALL>();

        const int32_t endAttempt = tiling_.startAttempt + tiling_.maxAttempts;
        for (int32_t attempt = tiling_.startAttempt; attempt < endAttempt; ++attempt) {
            const int32_t relativeAttempt = attempt - tiling_.startAttempt;
            const uint16_t kappa = static_cast<uint16_t>(attempt * tiling_.l);
            int64_t stageStart = SignProfileStart();
            for (int32_t task = owner; task < tiling_.l; task += workers)
                ComputeSignYTask(task, kappa, seed);
            SignTeamBarrier();
            AccumulateSignProfile(expandMaskCycles, stageStart);

            stageStart = SignProfileStart();
            for (int32_t task = owner; task < tiling_.k; task += workers)
                ComputeSignMatrixRow(task);
            SignTeamBarrier();
            AccumulateSignProfile(matrixCycles, stageStart);

            stageStart = SignProfileStart();
            if (owner == 0) {
                AscendC::DataCopy(packed,
                                  workspaceBytes_[kMldsaFlowPackedW1Offset],
                                  tiling_.k * tiling_.w1PackedBytes);
                AscendC::PipeBarrier<PIPE_ALL>();
                HashSignChallenge(seed, packed);
                SampleChallenge(data, seed, 256);
                Forward(data);
                WritePoly(kMldsaFlowCpPoly, data);
                AscendC::PipeBarrier<PIPE_ALL>();
            }
            SignTeamBarrier();
            AccumulateSignProfile(challengeCycles, stageStart);

            stageStart = SignProfileStart();
            const int32_t responseTasks = tiling_.l + 2 * tiling_.k;
            for (int32_t task = owner; task < responseTasks; task += workers)
                ComputeSignResponseTask(task);
            SignTeamBarrier();
            if (owner == 0) {
                int32_t invalid = 0;
                int32_t rejectionMask = 0;
                LoadSignFlags(responseTasks);
                for (int32_t task = 0; task < responseTasks; ++task) {
                    const int32_t rejected = LoadedSignFlag(task);
                    invalid |= rejected;
                    if (rejected != 0)
                        rejectionMask |= 1 << task;
                }
                if (tiling_.profile != 0 && relativeAttempt < 8)
                    status_.SetValue(80 + relativeAttempt, rejectionMask);
                PublishSignControl(invalid != 0 ? 1 : 0);
            }
            SignTeamBarrier();
            AccumulateSignProfile(responseCycles, stageStart);
            if (ReadSignControl() != 0)
                continue;

            stageStart = SignProfileStart();
            for (int32_t task = owner; task < tiling_.k; task += workers)
                ComputeSignHintRow(task);
            SignTeamBarrier();
            if (owner == 0) {
                int32_t hintCount = 0;
                LoadSignFlags(tiling_.k);
                for (int32_t row = 0; row < tiling_.k; ++row)
                    hintCount += LoadedSignFlag(row);
                if (tiling_.profile != 0 && relativeAttempt < 8)
                    status_.SetValue(80 + relativeAttempt,
                                     status_.GetValue(80 + relativeAttempt) | (hintCount << 16));
                PublishSignControl(hintCount > tiling_.omega ? 1 : 0);
            }
            SignTeamBarrier();
            AccumulateSignProfile(hintCycles, stageStart);
            if (ReadSignControl() != 0)
                continue;

            stageStart = SignProfileStart();
            // ML-DSA-65 has a 48-byte ctilde. Publish one aligned 64-byte DMA
            // first; the first z row below overwrites the 16 padding bytes.
            if (owner == 0) {
                const int32_t challengeCopyBytes = ((tiling_.ctildeBytes + 31) / 32) * 32;
                for (int32_t i = tiling_.ctildeBytes; i < challengeCopyBytes; ++i)
                    seed.SetValue(256 + i, 0);
                AscendC::PipeBarrier<PIPE_ALL>();
                AscendC::DataCopy(signature_, seed[256], challengeCopyBytes);
                AscendC::PipeBarrier<PIPE_ALL>();
            }
            SignTeamBarrier();
            for (int32_t task = owner; task < tiling_.l; task += workers) {
                ReadPoly(data, kMldsaFlowYPoly + task);
                AscendC::PipeBarrier<PIPE_ALL>();
                PackZ(task, data, packed);
            }
            SignTeamBarrier();
            if (owner == 0) {
                PackSignHintsParallelResult();
                if (tiling_.profile == 0)
                    PublishStatus(0, attempt + 1);
            }
            SignTeamBarrier();
            AccumulateSignProfile(packCycles, stageStart);
            FinishSignProfile(wholeStart,
                              0,
                              attempt + 1,
                              expandMaskCycles,
                              matrixCycles,
                              challengeCycles,
                              responseCycles,
                              hintCycles,
                              packCycles);
            return;
        }

        if (owner == 0 && tiling_.profile == 0)
            PublishStatus(-1, tiling_.maxAttempts);
        FinishSignProfile(wholeStart,
                          -1,
                          tiling_.maxAttempts,
                          expandMaskCycles,
                          matrixCycles,
                          challengeCycles,
                          responseCycles,
                          hintCycles,
                          packCycles);
        SignTeamBarrier();
    }

#ifdef PQC_MLDSA_INDEPENDENT_ONLY
    __aicore__ inline bool ResponseNorm(AscendC::LocalTensor<int32_t> accumulator,
                                        AscendC::LocalTensor<int32_t> correction,
                                        int32_t bound,
                                        uint32_t mode) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        auto maximum = scratchBuf_.Get<int32_t>();
        MlDsaResponseNormVF((__ubuf__ int32_t*) accumulator.GetPhyAddr(),
                            (__ubuf__ int32_t*) correction.GetPhyAddr(),
                            (__ubuf__ int32_t*) maximum.GetPhyAddr(),
                            mode);
        AscendC::PipeBarrier<PIPE_ALL>();
        return maximum.GetValue(0) >= bound;
#else
        return false;
#endif
    }
#endif
#if PQC_MLDSA_DUAL_Y && defined(PQC_MLDSA_INDEPENDENT_ONLY) && defined(__NPU_ARCH__) &&            \
    __NPU_ARCH__ == 3510
    template <int Count>
    __aicore__ inline void SampleYGroup(uint16_t nonce,
                                        int32_t column,
                                        AscendC::LocalTensor<uint8_t> seed,
                                        AscendC::LocalTensor<int32_t> data) {
        EnsureSingleTables();
        auto input = hashInputBuf_.Get<uint32_t>();
        AscendC::Duplicate(input, 0U, (Count > 4 ? 1536 : 768));
        AscendC::PipeBarrier<PIPE_ALL>();
        auto bytes = hashInputBuf_.Get<uint8_t>();
        for (int side = 0; side < Count; ++side)
            AscendC::DataCopy(bytes[side * 256], seed[192], 64);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int side = 0; side < Count; ++side) {
            input.SetValue(side * 64 + 16, uint32_t(uint16_t(nonce + side)) | 0x1f0000U);
            input.SetValue(side * 64 + 33, 0x80000000U);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
#if PQC_MLDSA_MANY_Y
        if constexpr (Count == 5)
            KeccakMany5MaskSqueeze(
                (__ubuf__ uint32_t*) input.GetPhyAddr(),
                (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr(),
                tiling_.zPackedBytes / 4);
        else if constexpr (Count == 7)
            KeccakMany7MaskSqueeze(
                (__ubuf__ uint32_t*) input.GetPhyAddr(),
                (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr(),
                tiling_.zPackedBytes / 4);
        else
#endif
#if PQC_MLDSA_QUAD_Y
            if constexpr (Count == 4)
            KeccakQuadMaskSqueeze((__ubuf__ uint32_t*) input.GetPhyAddr(),
                                  (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr(),
                                  tiling_.zPackedBytes / 4);
        else
#endif
            KeccakDualMaskSqueeze((__ubuf__ uint32_t*) input.GetPhyAddr(),
                                  (__ubuf__ uint32_t*) singleTableBuf_.Get<uint32_t>().GetPhyAddr(),
                                  tiling_.zPackedBytes / 4);
        AscendC::PipeBarrier<PIPE_ALL>();
        auto cache = polyCacheBuf_.Get<int32_t>();
        for (int side = 0; side < Count; ++side) {
            DsaExpandMaskNttVF(
                (__ubuf__ int32_t*) cache[(kMldsaFlowYPoly + column + side) * 256].GetPhyAddr(),
                (__ubuf__ int32_t*) cache[(kMldsaFlowYHatPoly + column + side) * 256].GetPhyAddr(),
                (__ubuf__ uint32_t*) input[side * (Count == 2 ? 256 : 192)].GetPhyAddr(),
                (__ubuf__ int32_t*) montRootsBuf_.Get<int32_t>().GetPhyAddr(),
                tiling_.zPackedBytes == 576 ? 18 : 20);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }
#endif
    __aicore__ inline bool TrySignCandidate(uint16_t kappa,
                                            AscendC::LocalTensor<uint8_t> seed,
                                            AscendC::LocalTensor<uint8_t> packed,
                                            AscendC::LocalTensor<int32_t> data,
                                            AscendC::LocalTensor<int32_t> rhs,
                                            AscendC::LocalTensor<int32_t> accumulator,
                                            AscendC::LocalTensor<int32_t> product,
                                            AscendC::LocalTensor<int32_t> scratch,
                                            AscendC::LocalTensor<int32_t> term) {
        // ExpandMask and preserve both y and NTT(y). The dedicated YHat slots
        // keep the expanded matrix immutable across rejection attempts.
        int32_t column = 0;
#if PQC_MLDSA_DUAL_Y && defined(PQC_MLDSA_INDEPENDENT_ONLY) && defined(__NPU_ARCH__) &&            \
    __NPU_ARCH__ == 3510
        if (cacheEnabled_ && ArithmeticFlag(2048) && ArithmeticFlag(512)) {
#if PQC_MLDSA_MANY_Y
            if (manyYEnabled_ && tiling_.l == 5) {
                SampleYGroup<5>(kappa, 0, seed, data);
                column = 5;
            } else if (manyYEnabled_ && tiling_.l == 7) {
                SampleYGroup<7>(kappa, 0, seed, data);
                column = 7;
            }
#endif
#if PQC_MLDSA_QUAD_Y
            for (; column + 3 < tiling_.l; column += 4)
                SampleYGroup<4>(uint16_t(kappa + column), column, seed, data);
#endif
            for (; column + 1 < tiling_.l; column += 2)
                SampleYGroup<2>(uint16_t(kappa + column), column, seed, data);
        }
#endif
        for (; column < tiling_.l; ++column) {
            SampleY(static_cast<uint16_t>(kappa + column), data, seed, packed);
            AscendC::PipeBarrier<PIPE_ALL>();
            WritePoly(kMldsaFlowYPoly + column, data);
            AscendC::PipeBarrier<PIPE_ALL>();
            Forward(data);
            WritePoly(kMldsaFlowYHatPoly + column, data);
            AscendC::PipeBarrier<PIPE_ALL>();
        }

        // w = invNTT(A_hat .* y_hat), followed by coefficient-domain
        // decomposition. Both halves remain device-resident for rejection and
        // hint generation.
        for (int32_t row = 0; row < tiling_.k; ++row) {
#if PQC_MLDSA_FUSED_DOT && defined(PQC_MLDSA_INDEPENDENT_ONLY) && defined(__NPU_ARCH__) &&         \
    __NPU_ARCH__ == 3510
            if (cacheEnabled_) {
                auto cache = polyCacheBuf_.Get<int32_t>();
                MlDsaMatrixDotVF(
                    (__ubuf__ int32_t*) accumulator.GetPhyAddr(),
                    (__ubuf__ int32_t*) cache[(kMldsaFlowMatrixPoly + row * tiling_.l) * 256]
                        .GetPhyAddr(),
                    (__ubuf__ int32_t*) cache[kMldsaFlowYHatPoly * 256].GetPhyAddr(),
                    tiling_.l);
                AscendC::PipeBarrier<PIPE_ALL>();
            } else
#endif
            {
                AscendC::Duplicate(accumulator, 0, kPolynomialDegree);
                for (int32_t column = 0; column < tiling_.l; ++column) {
                    ReadPoly(data, kMldsaFlowMatrixPoly + row * tiling_.l + column);
                    ReadPoly(rhs, kMldsaFlowYHatPoly + column);
                    AscendC::PipeBarrier<PIPE_ALL>();
                    Multiply(product, data, rhs);
                    AddMod(accumulator, accumulator, product, scratch, term, kQ, kPolynomialDegree);
                    AscendC::PipeBarrier<PIPE_ALL>();
                }
            }
            Inverse(accumulator);
            CanonicalizeSigned(accumulator, scratch, term, kQ, kPolynomialDegree);
            AscendC::PipeBarrier<PIPE_ALL>();
            SplitPolynomial(accumulator, data, rhs);
            AscendC::PipeBarrier<PIPE_ALL>();
            WritePoly(kMldsaFlowW0Poly + row, data);
            WritePoly(kMldsaFlowW1Poly + row, rhs);
            AscendC::PipeBarrier<PIPE_ALL>();
            PackW1(row, rhs, packed);
        }

        HashSignChallenge(seed, packed);
        SampleSparseChallenge(data, seed, 256);

        // Fused convolution, response update, and norm gate. Preserve the
        // polynomial order and first accepted nonce of the reference path.
        for (int row = 0; row < tiling_.l; ++row)
            if (SparseResponse(kMldsaFlowS1Poly + row,
                               kMldsaFlowYPoly + row,
                               tiling_.gamma1 - tiling_.beta,
                               0))
                return false;
        for (int row = 0; row < tiling_.k; ++row) {
            if (SparseResponse(kMldsaFlowS2Poly + row,
                               kMldsaFlowW0Poly + row,
                               tiling_.gamma2 - tiling_.beta,
                               1))
                return false;
            if (SparseResponse(kMldsaFlowT0Poly + row, kMldsaFlowW0Poly + row, tiling_.gamma2, 2))
                return false;
        }

        return PackSign(seed, packed, data, rhs);
    }

    /**
     * Sign：独立请求签名主循环。
     * PrepareSignHashes → LoadSignSecrets → 至多 maxAttempts 次 TrySignCandidate → PublishStatus。
     */
    __aicore__ inline void Sign() {
        auto seed = seedBuf_.Get<uint8_t>();
        auto packed = packedBuf_.Get<uint8_t>();
        auto data = dataBuf_.Get<int32_t>();
        auto rhs = rhsBuf_.Get<int32_t>();
        auto accumulator = accumulatorBuf_.Get<int32_t>();
        auto product = productBuf_.Get<int32_t>();
        auto scratch = scratchBuf_.Get<int32_t>();
        auto term = termBuf_.Get<int32_t>();

        PrepareSignHashes(seed);
        LoadSignSecrets();
        for (int32_t attempt = 0; attempt < tiling_.maxAttempts; ++attempt) {
            const uint16_t kappa = static_cast<uint16_t>(attempt * tiling_.l);
            if (TrySignCandidate(
                    kappa, seed, packed, data, rhs, accumulator, product, scratch, term)) {
                PublishStatus(0, attempt + 1);
                return;
            }
        }
        PublishStatus(-1, tiling_.maxAttempts);
    }

    /**
     * Verify：独立请求验签。
     * 解包 z / 采样 c / 矩阵乘重构 → 比 c̃；失败码经 PublishStatus 回 Host。
     */
    __aicore__ inline void Verify() {
        auto seed = seedBuf_.Get<uint8_t>();
        auto packed = packedBuf_.Get<uint8_t>();
        auto data = dataBuf_.Get<int32_t>();
        auto rhs = rhsBuf_.Get<int32_t>();
        auto accumulator = accumulatorBuf_.Get<int32_t>();
        auto product = productBuf_.Get<int32_t>();
        auto scratch = scratchBuf_.Get<int32_t>();
        auto term = termBuf_.Get<int32_t>();

        for (int32_t i = 0; i < tiling_.ctildeBytes; ++i)
            seed.SetValue(128 + i, signature_.GetValue(i));
        HashPublicKeyAndMessage(seed);
        if (tiling_.maxAttempts != 0) {
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(workspaceBytes_[kVerifyDebugOffset], seed, 192);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        for (int32_t row = 0; row < tiling_.l; ++row) {
            if (UnpackZ(row, data, packed)) {
                PublishStatus(101 + row, 0);
                return;
            }
            if (ArithmeticFlag(32768))
                continue;
            Forward(data);
            AscendC::PipeBarrier<PIPE_ALL>();
            WritePoly(kMldsaFlowYPoly + row, data);
            AscendC::PipeBarrier<PIPE_ALL>();
        }

        SampleChallenge(data, seed, 128);
        Forward(data);
        WritePoly(kMldsaFlowCpPoly, data);
        AscendC::PipeBarrier<PIPE_ALL>();

        for (int32_t row = 0; row < tiling_.k; ++row) {
#if PQC_MLDSA_FUSED_DOT && defined(PQC_MLDSA_INDEPENDENT_ONLY) && defined(__NPU_ARCH__) &&         \
    __NPU_ARCH__ == 3510
            if (cacheEnabled_) {
                auto cache = polyCacheBuf_.Get<int32_t>();
                MlDsaMatrixDotVF(
                    (__ubuf__ int32_t*) accumulator.GetPhyAddr(),
                    (__ubuf__ int32_t*) cache[(kMldsaFlowMatrixPoly + row * tiling_.l) * 256]
                        .GetPhyAddr(),
                    (__ubuf__ int32_t*) cache[kMldsaFlowYPoly * 256].GetPhyAddr(),
                    tiling_.l);
                AscendC::PipeBarrier<PIPE_ALL>();
            } else
#endif
            {
                AscendC::Duplicate(accumulator, 0, kPolynomialDegree);
                for (int32_t column = 0; column < tiling_.l; ++column) {
                    ReadPoly(data, kMldsaFlowMatrixPoly + row * tiling_.l + column);
                    ReadPoly(rhs, kMldsaFlowYPoly + column);
                    AscendC::PipeBarrier<PIPE_ALL>();
                    Multiply(product, data, rhs);
                    AddMod(accumulator, accumulator, product, scratch, term, kQ, kPolynomialDegree);
                    AscendC::PipeBarrier<PIPE_ALL>();
                }
            }
            UnpackT1(row, data);
            Forward(data);
            ReadPoly(rhs, kMldsaFlowCpPoly);
            AscendC::PipeBarrier<PIPE_ALL>();
            Multiply(product, data, rhs);
            SubMod(accumulator, accumulator, product, scratch, term, kQ, kPolynomialDegree);
            Inverse(accumulator);
            CanonicalizeSigned(accumulator, scratch, term, kQ, kPolynomialDegree);
            if (!DecodeHints(row, rhs)) {
                PublishStatus(201 + row, 0);
                return;
            }
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
            if (ArithmeticFlag(128)) {
                AscendC::PipeBarrier<PIPE_ALL>();
                MlDsaRoundVF((__ubuf__ int32_t*) accumulator.GetPhyAddr(),
                             (__ubuf__ int32_t*) accumulator.GetPhyAddr(),
                             (__ubuf__ int32_t*) rhs.GetPhyAddr(),
                             tiling_.gamma2,
                             1);
                AscendC::PipeBarrier<PIPE_ALL>();
            } else
#endif
                for (int32_t i = 0; i < kPolynomialDegree; ++i) {
                    accumulator.SetValue(
                        i, UseHint(accumulator.GetValue(i), rhs.GetValue(i), tiling_.gamma2));
                }
            PackW1(row, accumulator, packed);
        }

        if (tiling_.maxAttempts != 0) {
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(workspaceBytes_[kVerifyDebugOffset + 192],
                              packed,
                              tiling_.k * tiling_.w1PackedBytes);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        HashMuAndW1(seed, packed, 192);
        if (tiling_.maxAttempts != 0) {
            AscendC::PipeBarrier<PIPE_ALL>();
            AscendC::DataCopy(
                workspaceBytes_[kVerifyDebugOffset + 192 + tiling_.k * tiling_.w1PackedBytes],
                seed[192],
                tiling_.ctildeBytes);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
        int32_t mismatch = 0;
        for (int32_t i = 0; i < tiling_.ctildeBytes; ++i)
            mismatch |= static_cast<int32_t>(seed.GetValue(128 + i) ^ seed.GetValue(192 + i));
        PublishStatus(mismatch == 0 ? 0 : 301, 0);
    }

private:
    PqcMldsaFlowTiling tiling_{};
    AscendC::TPipe pipe_;
    bool singleReady_ = false;
    bool manyYEnabled_ = false;
#if PQC_MLDSA_VECTOR_IO
    AscendC::TBuf<AscendC::TPosition::VECCALC> hintCompactBuf_;
#endif
    bool cacheEnabled_ = false;
    AscendC::TBuf<AscendC::TPosition::VECCALC> polyCacheBuf_;
#if PQC_MLDSA_MONT_NTT
    AscendC::TBuf<AscendC::TPosition::VECCALC> montRootsBuf_;
#endif
#if PQC_MLDSA_SPARSE_WINDOW
    AscendC::TBuf<AscendC::TPosition::VECCALC> sparseWindowBuf_;
#endif
    AscendC::TBuf<AscendC::TPosition::VECCALC> singleStateBuf_, singleTableBuf_, hashInputBuf_;
    AscendC::GlobalTensor<uint8_t> message_, context_, key_, signature_;
    AscendC::GlobalTensor<uint8_t> randomness_;
    AscendC::GlobalTensor<int32_t> workspace_, roots_, status_;
    AscendC::GlobalTensor<uint8_t> workspaceBytes_;
    AscendC::GlobalTensor<uint32_t> gatherLutGm_;
    AscendC::TBuf<AscendC::TPosition::VECCALC> dataBuf_, rhsBuf_;
    AscendC::TBuf<AscendC::TPosition::VECCALC> accumulatorBuf_, productBuf_;
    AscendC::TBuf<AscendC::TPosition::VECCALC> termBuf_, scratchBuf_;
    AscendC::TBuf<AscendC::TPosition::VECCALC> rootsBuf_, gatherLutBuf_;
    AscendC::TBuf<AscendC::TPosition::VECCALC> seedBuf_, packedBuf_;
    int32_t signBarrierEpoch_ = 0;
};

} // namespace ascend_pqc

#ifndef PQC_MLDSA_INDEPENDENT_ONLY
// 【设备入口】mldsa_flow_sign44 — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void mldsa_flow_sign44(GM_ADDR message,
                                                        GM_ADDR context,
                                                        GM_ADDR key,
                                                        GM_ADDR signature,
                                                        GM_ADDR randomness,
                                                        GM_ADDR workspace,
                                                        GM_ADDR roots,
                                                        GM_ADDR status,
                                                        PqcMldsaFlowTiling tiling) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    tiling.operation = static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::Sign);
    ascend_pqc::MlDsaFlowKernel kernel;
    kernel.Init(message, context, key, signature, randomness, workspace, roots, status, tiling);
    kernel.Process();
    kernel.EraseHashScratch();
}

// 【设备入口】mldsa_flow_expand_matrix44 — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void mldsa_flow_expand_matrix44(GM_ADDR message,
                                                                 GM_ADDR context,
                                                                 GM_ADDR key,
                                                                 GM_ADDR signature,
                                                                 GM_ADDR randomness,
                                                                 GM_ADDR workspace,
                                                                 GM_ADDR roots,
                                                                 GM_ADDR status,
                                                                 PqcMldsaFlowTiling tiling) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    tiling.operation = static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::ExpandMatrix);
    ascend_pqc::MlDsaFlowKernel kernel;
    kernel.Init(message, context, key, signature, randomness, workspace, roots, status, tiling);
    kernel.Process();
    kernel.EraseHashScratch();
}

// 【设备入口】mldsa_flow_prepare_sign44 — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void mldsa_flow_prepare_sign44(GM_ADDR message,
                                                                GM_ADDR context,
                                                                GM_ADDR key,
                                                                GM_ADDR signature,
                                                                GM_ADDR randomness,
                                                                GM_ADDR workspace,
                                                                GM_ADDR roots,
                                                                GM_ADDR status,
                                                                PqcMldsaFlowTiling tiling) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    tiling.operation = static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::PrepareSign);
    ascend_pqc::MlDsaFlowKernel kernel;
    kernel.Init(message, context, key, signature, randomness, workspace, roots, status, tiling);
    kernel.Process();
    kernel.EraseHashScratch();
}

// 【设备入口】mldsa_flow_verify44 — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void mldsa_flow_verify44(GM_ADDR message,
                                                          GM_ADDR context,
                                                          GM_ADDR key,
                                                          GM_ADDR signature,
                                                          GM_ADDR randomness,
                                                          GM_ADDR workspace,
                                                          GM_ADDR roots,
                                                          GM_ADDR status,
                                                          PqcMldsaFlowTiling tiling) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    tiling.operation = static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::Verify);
    ascend_pqc::MlDsaFlowKernel kernel;
    kernel.Init(message, context, key, signature, randomness, workspace, roots, status, tiling);
    kernel.Process();
    kernel.EraseHashScratch();
}

// 【设备入口】mldsa_flow_verify_batch44 — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void mldsa_flow_verify_batch44(GM_ADDR message,
                                                                GM_ADDR context,
                                                                GM_ADDR key,
                                                                GM_ADDR signature,
                                                                GM_ADDR randomness,
                                                                GM_ADDR workspace,
                                                                GM_ADDR roots,
                                                                GM_ADDR status,
                                                                PqcMldsaFlowTiling tiling) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int32_t request = static_cast<int32_t>(AscendC::GetBlockIdx());
    if (request >= tiling.coreCount)
        return;
    tiling.operation = static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::VerifyBatch44);
    auto messageBase = reinterpret_cast<__gm__ uint8_t*>(message);
    auto contextBase = reinterpret_cast<__gm__ uint8_t*>(context);
    auto keyBase = reinterpret_cast<__gm__ uint8_t*>(key);
    auto signatureBase = reinterpret_cast<__gm__ uint8_t*>(signature);
    auto randomnessBase = reinterpret_cast<__gm__ uint8_t*>(randomness);
    auto workspaceBase = reinterpret_cast<__gm__ uint8_t*>(workspace);
    auto statusBase = reinterpret_cast<__gm__ uint8_t*>(status);
    ascend_pqc::MlDsaFlowKernel kernel;
    kernel.Init(messageBase + request * tiling.messageBytes,
                contextBase + request * tiling.contextBytes,
                keyBase + request * 1312,
                signatureBase + request * 2420,
                randomnessBase + request * 32,
                workspaceBase + request * ascend_pqc::kMldsaFlowWorkspaceBytes,
                roots,
                statusBase + request * 512,
                tiling);
    kernel.Process();
    kernel.EraseHashScratch();
}

#else
// Independent-request scheduling needs no cross-AIV barriers. Logical blocks
// beyond the physical AIV count are scheduled as earlier requests complete.
//
// 【批处理主入口】mldsa_flow_independent_batch
// - 一块 AIV 对应 tiling 中的一个独立请求（SignIndependent / VerifyIndependent）。
// - Host：PqcMldsaBatchRuntime::Run → aclrtlaunch_*_independent_batch。
// - 无跨 AIV barrier；逻辑 block 可大于物理 AIV，由运行时轮转调度。
extern "C" __global__ __aicore__ void mldsa_flow_independent_batch(GM_ADDR message,
                                                                   GM_ADDR context,
                                                                   GM_ADDR key,
                                                                   GM_ADDR signature,
                                                                   GM_ADDR randomness,
                                                                   GM_ADDR workspace,
                                                                   GM_ADDR roots,
                                                                   GM_ADDR status,
                                                                   PqcMldsaFlowTiling tiling) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    const int request = AscendC::GetBlockIdx();
    if (request >= tiling.coreCount)
        return;
    const bool sign =
        tiling.operation == static_cast<int>(ascend_pqc::MldsaFlowOperation::SignIndependent);
    const int keyStride = sign ? tiling.secretKeyBytes : tiling.publicKeyBytes;
    const int signatureStride = (tiling.signatureBytes + 31) & ~31;
    const int messageStride = (tiling.messageBytes + 31) & ~31;
    const int contextStride = (tiling.contextBytes + 31) & ~31;
    const uint64_t index = static_cast<uint64_t>(request);
    tiling.profile = 0;
    tiling.coreCount = 1;
    ascend_pqc::MlDsaFlowKernel kernel;
    kernel.Init(message + index * messageStride,
                context + index * contextStride,
                key + index * keyStride,
                signature + index * signatureStride,
                randomness + index * 32,
                workspace + index * ascend_pqc::kMldsaFlowWorkspaceBytes,
                roots,
                status + index * 512,
                tiling);
    kernel.ProcessIndependent();
    kernel.EraseHashScratch();
}
#endif
