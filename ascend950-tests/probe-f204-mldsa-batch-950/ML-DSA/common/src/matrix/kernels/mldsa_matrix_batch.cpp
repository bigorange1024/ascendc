/**
 * ML-DSA 矩阵批展开设备核（ExpandA）。
 *
 * tiling：profile=SIMD 宽；coreCount=请求数；startAttempt=物理 AIV；
 *         maxAttempts 低位控制 unpack/transpose；operation 区分 KeyGen/Sign/Verify。
 * Host 可在 independent_batch 之前 launch，把矩阵落到 workspace。
 */
#include "mldsa_matrix_sampling_vf.hpp"
#include "batch_permutation.hpp"

// profile = independent SHAKE states per tile (8..64); coreCount = requests;
// startAttempt = physical AIVs; maxAttempts = vector rejection/transpose.
__aicore__ inline void MldsaMatrixBatchImpl(GM_ADDR keys, GM_ADDR workspace, PqcMldsaFlowTiling t) {
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
    using namespace ascend_pqc;
    const bool keygen = t.operation == 7;
    const uint32_t workspaceStride = keygen ? kMldsaKeygenWorkspaceBytes : kMldsaFlowWorkspaceBytes;
    const uint32_t matrixOffset = keygen ? kMldsaKeygenMatrixOffset : 0;
    const uint32_t width = t.profile, perRequest = t.k * t.l;
    const bool unpack = (t.maxAttempts & 1) != 0;
    const uint32_t tasks = t.coreCount * perRequest, groups = (tasks + width - 1) / width;
    const uint32_t keyStride = keygen ? workspaceStride
                               : t.operation == int(MldsaFlowOperation::SignIndependent)
                                   ? t.secretKeyBytes
                                   : t.publicKeyBytes;
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> stateBuf, tempBuf, rcBuf, seedBuf, polyBuf,
        candidateBuf, cursorBuf, transposeBuf;
    pipe.InitBuffer(stateBuf, 12800);
    pipe.InitBuffer(tempBuf, PQC_BATCH_TEMP_WORDS * 4);
    pipe.InitBuffer(rcBuf, 512);
    pipe.InitBuffer(seedBuf, PQC_MATRIX_VECTOR_INIT ? 160 : 32);
    pipe.InitBuffer(polyBuf, unpack ? kMatrixPolyWords * 4 : width * 1024);
    pipe.InitBuffer(candidateBuf, 56 * 64 * 4);
    pipe.InitBuffer(cursorBuf, 256);
    pipe.InitBuffer(transposeBuf, unpack ? width * 1024 : 32);
    auto state = stateBuf.Get<uint32_t>(), temp = tempBuf.Get<uint32_t>(),
         rc = rcBuf.Get<uint32_t>();
    for (uint32_t r = 0; r < 24; ++r) {
        rc.SetValue(2 * r, uint32_t(sha3::RoundConstants[r]));
        rc.SetValue(2 * r + 1, uint32_t(sha3::RoundConstants[r] >> 32));
    }
    for (uint32_t group = AscendC::GetBlockIdx(); group < groups; group += t.startAttempt) {
        const uint32_t start = group * width,
                       active = tasks - start < width ? tasks - start : width;
        AscendC::Duplicate(state, 0U, 3200);
        AscendC::PipeBarrier<PIPE_ALL>();
#if PQC_MATRIX_VECTOR_INIT
        const uint32_t firstRequest = start / perRequest;
        const uint32_t requestCount = (start % perRequest + active + perRequest - 1) / perRequest;
#pragma nounroll
        for (uint32_t r = 0; r < requestCount; ++r) {
            AscendC::GlobalTensor<uint32_t> rho;
            rho.SetGlobalBuffer((__gm__ uint32_t*) (keys + uint64_t(firstRequest + r) * keyStride));
            AscendC::DataCopy(seedBuf.Get<uint32_t>()[r * 8], rho, 8);
        }
        AscendC::PipeBarrier<PIPE_ALL>();
        asc_vf_call<PqcMatrixSeedInit>((__ubuf__ uint32_t*) state.GetPhyAddr(),
                                       (__ubuf__ uint32_t*) seedBuf.Get<uint32_t>().GetPhyAddr(),
                                       start % perRequest,
                                       perRequest,
                                       t.l,
                                       active,
                                       false);
        AscendC::PipeBarrier<PIPE_ALL>();
#else
        int cached = -1;
        for (uint32_t s = 0; s < active; ++s) {
            const uint32_t request = (start + s) / perRequest, task = (start + s) % perRequest;
            if (cached != int(request)) {
                AscendC::GlobalTensor<uint32_t> rho;
                rho.SetGlobalBuffer(
                    reinterpret_cast<__gm__ uint32_t*>(keys + uint64_t(request) * keyStride), 8);
                AscendC::DataCopy(seedBuf.Get<uint32_t>(), rho, 8);
                AscendC::PipeBarrier<PIPE_ALL>();
                cached = request;
            }
            for (uint32_t word = 0; word < 8; ++word)
                state.SetValue(word * 64 + s, seedBuf.Get<uint32_t>().GetValue(word));
            state.SetValue(8 * 64 + s, (task % t.l) | ((task / t.l) << 8) | 0x1f0000U);
            state.SetValue(41 * 64 + s, 0x80000000U);
        }
#endif
        uint32_t counts[64] = {};
        uint32_t remaining = active;
        AscendC::Duplicate(cursorBuf.Get<uint32_t>(), 0U, 64);
        while (remaining) {
            AscendC::PipeBarrier<PIPE_ALL>();
            auto* a = reinterpret_cast<__ubuf__ uint32_t*>(state.GetPhyAddr());
            auto* b = reinterpret_cast<__ubuf__ uint32_t*>(temp.GetPhyAddr());
            auto* c = reinterpret_cast<__ubuf__ uint32_t*>(rc.GetPhyAddr());
            PqcBatchPermutation(a, b, c);
            AscendC::PipeBarrier<PIPE_V>();
            if (unpack) {
                asc_vf_call<MatrixSampleVector>(
                    a,
                    reinterpret_cast<__ubuf__ uint32_t*>(polyBuf.Get<uint32_t>().GetPhyAddr()),
                    reinterpret_cast<__ubuf__ uint32_t*>(cursorBuf.Get<uint32_t>().GetPhyAddr()),
                    active);
                AscendC::PipeBarrier<PIPE_ALL>();
                remaining = 0;
                for (uint32_t s = 0; s < active; ++s)
                    if (cursorBuf.Get<uint32_t>().GetValue(s) < 256)
                        ++remaining;
                continue;
            }
            asc_vf_call<MatrixCandidates>(
                a, reinterpret_cast<__ubuf__ uint32_t*>(candidateBuf.Get<uint32_t>().GetPhyAddr()));
            AscendC::PipeBarrier<PIPE_ALL>();
            auto candidates = candidateBuf.Get<uint32_t>();
            for (uint32_t s = 0; s < active; ++s) {
                if (counts[s] == 256)
                    continue;
                auto polynomial = polyBuf.Get<int32_t>()[s * 256];
                for (uint32_t p = 0; p < 56 && counts[s] < 256; ++p) {
                    const uint32_t value = candidates.GetValue(p * 64 + s);
                    if (value < 8380417U)
                        polynomial.SetValue(counts[s]++, int32_t(value));
                }
                if (counts[s] == 256)
                    --remaining;
            }
        }
        AscendC::PipeBarrier<PIPE_ALL>();
#if PQC_MATRIX_POLY_LAYOUT != 3
        if (unpack) {
            asc_vf_call<MatrixTranspose>(
                reinterpret_cast<__ubuf__ uint32_t*>(polyBuf.Get<uint32_t>().GetPhyAddr()),
                reinterpret_cast<__ubuf__ uint32_t*>(transposeBuf.Get<uint32_t>().GetPhyAddr()),
                active);
            AscendC::PipeBarrier<PIPE_ALL>();
        }
#endif
        for (uint32_t s = 0; s < active; ++s) {
            const uint32_t request = (start + s) / perRequest, task = (start + s) % perRequest;
            AscendC::GlobalTensor<int32_t> out;
            out.SetGlobalBuffer(
                reinterpret_cast<__gm__ int32_t*>(workspace + uint64_t(request) * workspaceStride +
                                                  matrixOffset) +
                    task * 256,
                256);
#if PQC_MATRIX_POLY_LAYOUT == 3
            AscendC::DataCopy(out, polyBuf.Get<int32_t>()[s * (unpack ? 264 : 256)], 256);
#else
            AscendC::DataCopy(out, (unpack ? transposeBuf : polyBuf).Get<int32_t>()[s * 256], 256);
#endif
        }
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    if (t.operation == int(MldsaFlowOperation::VerifyIndependent) && t.messageBytes != 0) {
        const uint32_t capacity = width * 1024;
        const uint32_t halfWidth = capacity / keyStride < 32 ? capacity / keyStride : 32;
        const uint32_t hashWidth = unpack ? halfWidth * 2 : halfWidth;
        const uint32_t hashGroups = (t.coreCount + hashWidth - 1) / hashWidth;
        for (uint32_t group = AscendC::GetBlockIdx(); group < hashGroups; group += t.startAttempt) {
            const uint32_t first = group * hashWidth, active = t.coreCount - first < hashWidth
                                                                   ? t.coreCount - first
                                                                   : hashWidth;
            auto input = polyBuf.Get<uint32_t>();
            AscendC::GlobalTensor<uint32_t> pk;
            pk.SetGlobalBuffer((__gm__ uint32_t*) (keys + uint64_t(first) * keyStride));
            const uint32_t firstCount = active < halfWidth ? active : halfWidth;
            AscendC::DataCopy(input, pk, firstCount * keyStride / 4);
            if (active > halfWidth)
                AscendC::DataCopy(transposeBuf.Get<uint32_t>(),
                                  pk[halfWidth * keyStride / 4],
                                  (active - halfWidth) * keyStride / 4);
            AscendC::Duplicate(state, 0U, 3200);
            AscendC::PipeBarrier<PIPE_ALL>();
            auto* a = (__ubuf__ uint32_t*) state.GetPhyAddr();
            auto* b = (__ubuf__ uint32_t*) temp.GetPhyAddr();
            auto* c = (__ubuf__ uint32_t*) rc.GetPhyAddr();
            for (uint32_t block = 0; block <= keyStride / 136U; ++block) {
                asc_vf_call<PublicKeyAbsorb>(
                    a,
                    (__ubuf__ uint32_t*) input.GetPhyAddr(),
                    (__ubuf__ uint32_t*) transposeBuf.Get<uint32_t>().GetPhyAddr(),
                    halfWidth,
                    keyStride / 4,
                    block,
                    active);
                AscendC::PipeBarrier<PIPE_V>();
                PqcBatchPermutation(a, b, c);
            }
            asc_vf_call<PublicKeyDigest>(
                a, (__ubuf__ uint32_t*) candidateBuf.Get<uint32_t>().GetPhyAddr(), active);
            AscendC::PipeBarrier<PIPE_ALL>();
            for (uint32_t s = 0; s < active; ++s) {
                AscendC::GlobalTensor<uint32_t> out;
                out.SetGlobalBuffer((__gm__ uint32_t*) (workspace +
                                                        uint64_t(first + s) * workspaceStride +
                                                        kMldsaFlowSharedSeedOffset));
                AscendC::DataCopy(out, candidateBuf.Get<uint32_t>()[s * 16], 16);
            }
            AscendC::PipeBarrier<PIPE_ALL>();
        }
    }
#endif
}

// 【设备入口】mldsa_matrix_batch — 950 批处理 launch 目标；分核/参数见文件头与 tiling。
extern "C" __global__ __aicore__ void
mldsa_matrix_batch(GM_ADDR keys, GM_ADDR workspace, PqcMldsaFlowTiling t) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    MldsaMatrixBatchImpl(keys, workspace, t);
}

extern "C" __global__ __aicore__ void mldsa_keygen_matrix_batch(GM_ADDR workspace,
                                                                PqcMldsaKeygenTiling shape) {
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    PqcMldsaFlowTiling t{};
    t.operation = 7;
    t.coreCount = shape.batch;
    t.profile = shape.shakeStates;
    t.startAttempt = shape.coreCount;
    t.k = shape.k;
    t.l = shape.l;
    t.maxAttempts = 1;
    MldsaMatrixBatchImpl(workspace, workspace, t);
}
