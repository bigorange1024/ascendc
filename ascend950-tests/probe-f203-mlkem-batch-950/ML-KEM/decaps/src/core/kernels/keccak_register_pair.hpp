/**
 * Keccak/SHAKE 设备侧辅助（批处理路径复用）。
 *
 * 为矩阵采样、噪声 PRF、DSA 哈希等提供置换/海绵原语；可含单条、双掩码、向量流水实现。
 * 本文件是算子积木，不单独 launch；由 matrix_batch / noise / flow 等核调用。
 */
#pragma once
#include "keccak_vector_pipeline.hpp"
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
namespace ascend_pqc {
// Pair low/high rotations before chi; retain both halves in registers.
template <int Source, int Rotation>
__simd_callee__ inline void RegisterPairRotate(__ubuf__ uint32_t* state,
                                               AscendC::Reg::RegTensor<uint32_t>& lo,
                                               AscendC::Reg::RegTensor<uint32_t>& hi,
                                               AscendC::Reg::RegTensor<uint32_t>& dl,
                                               AscendC::Reg::RegTensor<uint32_t>& dh,
                                               AscendC::Reg::MaskReg& m) {
    using namespace AscendC::Reg;
    LoadAlign(lo, state + Source * 128);
    LoadAlign(hi, state + Source * 128 + 64);
    Xor(lo, lo, dl, m);
    Xor(hi, hi, dh, m);
    if constexpr (Rotation != 0) {
        RegTensor<uint32_t> a, u, v;
        if constexpr (Rotation < 32) {
            a = lo;
            ShiftLefts(u, lo, int16_t(Rotation & 31), m);
            ShiftRights(v, hi, int16_t(32 - (Rotation & 31)), m);
            Or(lo, u, v, m);
            ShiftLefts(u, hi, int16_t(Rotation & 31), m);
            ShiftRights(v, a, int16_t(32 - (Rotation & 31)), m);
            Or(hi, u, v, m);
        } else {
            a = hi;
            ShiftLefts(u, hi, int16_t(Rotation & 31), m);
            ShiftRights(v, lo, int16_t(32 - (Rotation & 31)), m);
            Or(hi, u, v, m);
            ShiftLefts(u, lo, int16_t(Rotation & 31), m);
            ShiftRights(v, a, int16_t(32 - (Rotation & 31)), m);
            Or(lo, u, v, m);
            a = lo;
            lo = hi;
            hi = a;
        }
    }
}
template <bool Carry>
__simd_callee__ inline void RegisterPairRoundBody(__ubuf__ uint32_t* state,
                                                  __ubuf__ uint32_t* next,
                                                  __ubuf__ uint32_t* rc,
                                                  __ubuf__ uint32_t* parity) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<uint32_t>();
    RegTensor<uint32_t> d0l, d0h, d1l, d1h, d2l, d2h, d3l, d3h, d4l, d4h;
    if constexpr (Carry) {
        RegTensor<uint32_t> ll, lh, rl, rh;
        LoadAlign(ll, parity + 512);
        LoadAlign(lh, parity + 576);
        LoadAlign(rl, parity + 128);
        LoadAlign(rh, parity + 192);
        KeccakDelta64(d0l, d0h, ll, lh, rl, rh, m);
        LoadAlign(ll, parity + 0);
        LoadAlign(lh, parity + 64);
        LoadAlign(rl, parity + 256);
        LoadAlign(rh, parity + 320);
        KeccakDelta64(d1l, d1h, ll, lh, rl, rh, m);
        LoadAlign(ll, parity + 128);
        LoadAlign(lh, parity + 192);
        LoadAlign(rl, parity + 384);
        LoadAlign(rh, parity + 448);
        KeccakDelta64(d2l, d2h, ll, lh, rl, rh, m);
        LoadAlign(ll, parity + 256);
        LoadAlign(lh, parity + 320);
        LoadAlign(rl, parity + 512);
        LoadAlign(rh, parity + 576);
        KeccakDelta64(d3l, d3h, ll, lh, rl, rh, m);
        LoadAlign(ll, parity + 384);
        LoadAlign(lh, parity + 448);
        LoadAlign(rl, parity + 0);
        LoadAlign(rh, parity + 64);
        KeccakDelta64(d4l, d4h, ll, lh, rl, rh, m);
    } else {
        RegTensor<uint32_t> p0l, p0h, p1l, p1h, p2l, p2h, p3l, p3h, p4l, p4h;
        KeccakColumn64<0>(state, p0l, p0h, m);
        KeccakColumn64<1>(state, p1l, p1h, m);
        KeccakColumn64<2>(state, p2l, p2h, m);
        KeccakColumn64<3>(state, p3l, p3h, m);
        KeccakColumn64<4>(state, p4l, p4h, m);
        KeccakDelta64(d0l, d0h, p4l, p4h, p1l, p1h, m);
        KeccakDelta64(d1l, d1h, p0l, p0h, p2l, p2h, m);
        KeccakDelta64(d2l, d2h, p1l, p1h, p3l, p3h, m);
        KeccakDelta64(d3l, d3h, p2l, p2h, p4l, p4h, m);
        KeccakDelta64(d4l, d4h, p3l, p3h, p0l, p0h, m);
    }
    RegTensor<uint32_t> c0l, c0h, c1l, c1h, c2l, c2h, c3l, c3h, c4l, c4h;
    {
        RegTensor<uint32_t> b0l, b0h, b1l, b1h, b2l, b2h, b3l, b3h, b4l, b4h;
        RegisterPairRotate<0, 0>(state, b0l, b0h, d0l, d0h, m);
        RegisterPairRotate<6, 44>(state, b1l, b1h, d1l, d1h, m);
        RegisterPairRotate<12, 43>(state, b2l, b2h, d2l, d2h, m);
        RegisterPairRotate<18, 21>(state, b3l, b3h, d3l, d3h, m);
        RegisterPairRotate<24, 14>(state, b4l, b4h, d4l, d4h, m);
        RegTensor<uint32_t> u, v;
        Not(u, b1l, m);
        And(u, u, b2l, m);
        Xor(u, u, b0l, m);
        LoadAlign<uint32_t, LoadDist::DIST_BRC_B32>(v, rc + 0);
        Xor(u, u, v, m);
        StoreAlign(next + 0, u, m);
        if constexpr (Carry) {
            c0l = u;
        }
        Not(u, b2l, m);
        And(u, u, b3l, m);
        Xor(u, u, b1l, m);
        StoreAlign(next + 128, u, m);
        if constexpr (Carry) {
            c1l = u;
        }
        Not(u, b3l, m);
        And(u, u, b4l, m);
        Xor(u, u, b2l, m);
        StoreAlign(next + 256, u, m);
        if constexpr (Carry) {
            c2l = u;
        }
        Not(u, b4l, m);
        And(u, u, b0l, m);
        Xor(u, u, b3l, m);
        StoreAlign(next + 384, u, m);
        if constexpr (Carry) {
            c3l = u;
        }
        Not(u, b0l, m);
        And(u, u, b1l, m);
        Xor(u, u, b4l, m);
        StoreAlign(next + 512, u, m);
        if constexpr (Carry) {
            c4l = u;
        }
        Not(u, b1h, m);
        And(u, u, b2h, m);
        Xor(u, u, b0h, m);
        LoadAlign<uint32_t, LoadDist::DIST_BRC_B32>(v, rc + 1);
        Xor(u, u, v, m);
        StoreAlign(next + 64, u, m);
        if constexpr (Carry) {
            c0h = u;
        }
        Not(u, b2h, m);
        And(u, u, b3h, m);
        Xor(u, u, b1h, m);
        StoreAlign(next + 192, u, m);
        if constexpr (Carry) {
            c1h = u;
        }
        Not(u, b3h, m);
        And(u, u, b4h, m);
        Xor(u, u, b2h, m);
        StoreAlign(next + 320, u, m);
        if constexpr (Carry) {
            c2h = u;
        }
        Not(u, b4h, m);
        And(u, u, b0h, m);
        Xor(u, u, b3h, m);
        StoreAlign(next + 448, u, m);
        if constexpr (Carry) {
            c3h = u;
        }
        Not(u, b0h, m);
        And(u, u, b1h, m);
        Xor(u, u, b4h, m);
        StoreAlign(next + 576, u, m);
        if constexpr (Carry) {
            c4h = u;
        }
    }
    {
        RegTensor<uint32_t> b0l, b0h, b1l, b1h, b2l, b2h, b3l, b3h, b4l, b4h;
        RegisterPairRotate<3, 28>(state, b0l, b0h, d3l, d3h, m);
        RegisterPairRotate<9, 20>(state, b1l, b1h, d4l, d4h, m);
        RegisterPairRotate<10, 3>(state, b2l, b2h, d0l, d0h, m);
        RegisterPairRotate<16, 45>(state, b3l, b3h, d1l, d1h, m);
        RegisterPairRotate<22, 61>(state, b4l, b4h, d2l, d2h, m);
        RegTensor<uint32_t> u, v;
        Not(u, b1l, m);
        And(u, u, b2l, m);
        Xor(u, u, b0l, m);
        StoreAlign(next + 640, u, m);
        if constexpr (Carry) {
            Xor(c0l, c0l, u, m);
        }
        Not(u, b2l, m);
        And(u, u, b3l, m);
        Xor(u, u, b1l, m);
        StoreAlign(next + 768, u, m);
        if constexpr (Carry) {
            Xor(c1l, c1l, u, m);
        }
        Not(u, b3l, m);
        And(u, u, b4l, m);
        Xor(u, u, b2l, m);
        StoreAlign(next + 896, u, m);
        if constexpr (Carry) {
            Xor(c2l, c2l, u, m);
        }
        Not(u, b4l, m);
        And(u, u, b0l, m);
        Xor(u, u, b3l, m);
        StoreAlign(next + 1024, u, m);
        if constexpr (Carry) {
            Xor(c3l, c3l, u, m);
        }
        Not(u, b0l, m);
        And(u, u, b1l, m);
        Xor(u, u, b4l, m);
        StoreAlign(next + 1152, u, m);
        if constexpr (Carry) {
            Xor(c4l, c4l, u, m);
        }
        Not(u, b1h, m);
        And(u, u, b2h, m);
        Xor(u, u, b0h, m);
        StoreAlign(next + 704, u, m);
        if constexpr (Carry) {
            Xor(c0h, c0h, u, m);
        }
        Not(u, b2h, m);
        And(u, u, b3h, m);
        Xor(u, u, b1h, m);
        StoreAlign(next + 832, u, m);
        if constexpr (Carry) {
            Xor(c1h, c1h, u, m);
        }
        Not(u, b3h, m);
        And(u, u, b4h, m);
        Xor(u, u, b2h, m);
        StoreAlign(next + 960, u, m);
        if constexpr (Carry) {
            Xor(c2h, c2h, u, m);
        }
        Not(u, b4h, m);
        And(u, u, b0h, m);
        Xor(u, u, b3h, m);
        StoreAlign(next + 1088, u, m);
        if constexpr (Carry) {
            Xor(c3h, c3h, u, m);
        }
        Not(u, b0h, m);
        And(u, u, b1h, m);
        Xor(u, u, b4h, m);
        StoreAlign(next + 1216, u, m);
        if constexpr (Carry) {
            Xor(c4h, c4h, u, m);
        }
    }
    {
        RegTensor<uint32_t> b0l, b0h, b1l, b1h, b2l, b2h, b3l, b3h, b4l, b4h;
        RegisterPairRotate<1, 1>(state, b0l, b0h, d1l, d1h, m);
        RegisterPairRotate<7, 6>(state, b1l, b1h, d2l, d2h, m);
        RegisterPairRotate<13, 25>(state, b2l, b2h, d3l, d3h, m);
        RegisterPairRotate<19, 8>(state, b3l, b3h, d4l, d4h, m);
        RegisterPairRotate<20, 18>(state, b4l, b4h, d0l, d0h, m);
        RegTensor<uint32_t> u, v;
        Not(u, b1l, m);
        And(u, u, b2l, m);
        Xor(u, u, b0l, m);
        StoreAlign(next + 1280, u, m);
        if constexpr (Carry) {
            Xor(c0l, c0l, u, m);
        }
        Not(u, b2l, m);
        And(u, u, b3l, m);
        Xor(u, u, b1l, m);
        StoreAlign(next + 1408, u, m);
        if constexpr (Carry) {
            Xor(c1l, c1l, u, m);
        }
        Not(u, b3l, m);
        And(u, u, b4l, m);
        Xor(u, u, b2l, m);
        StoreAlign(next + 1536, u, m);
        if constexpr (Carry) {
            Xor(c2l, c2l, u, m);
        }
        Not(u, b4l, m);
        And(u, u, b0l, m);
        Xor(u, u, b3l, m);
        StoreAlign(next + 1664, u, m);
        if constexpr (Carry) {
            Xor(c3l, c3l, u, m);
        }
        Not(u, b0l, m);
        And(u, u, b1l, m);
        Xor(u, u, b4l, m);
        StoreAlign(next + 1792, u, m);
        if constexpr (Carry) {
            Xor(c4l, c4l, u, m);
        }
        Not(u, b1h, m);
        And(u, u, b2h, m);
        Xor(u, u, b0h, m);
        StoreAlign(next + 1344, u, m);
        if constexpr (Carry) {
            Xor(c0h, c0h, u, m);
        }
        Not(u, b2h, m);
        And(u, u, b3h, m);
        Xor(u, u, b1h, m);
        StoreAlign(next + 1472, u, m);
        if constexpr (Carry) {
            Xor(c1h, c1h, u, m);
        }
        Not(u, b3h, m);
        And(u, u, b4h, m);
        Xor(u, u, b2h, m);
        StoreAlign(next + 1600, u, m);
        if constexpr (Carry) {
            Xor(c2h, c2h, u, m);
        }
        Not(u, b4h, m);
        And(u, u, b0h, m);
        Xor(u, u, b3h, m);
        StoreAlign(next + 1728, u, m);
        if constexpr (Carry) {
            Xor(c3h, c3h, u, m);
        }
        Not(u, b0h, m);
        And(u, u, b1h, m);
        Xor(u, u, b4h, m);
        StoreAlign(next + 1856, u, m);
        if constexpr (Carry) {
            Xor(c4h, c4h, u, m);
        }
    }
    {
        RegTensor<uint32_t> b0l, b0h, b1l, b1h, b2l, b2h, b3l, b3h, b4l, b4h;
        RegisterPairRotate<4, 27>(state, b0l, b0h, d4l, d4h, m);
        RegisterPairRotate<5, 36>(state, b1l, b1h, d0l, d0h, m);
        RegisterPairRotate<11, 10>(state, b2l, b2h, d1l, d1h, m);
        RegisterPairRotate<17, 15>(state, b3l, b3h, d2l, d2h, m);
        RegisterPairRotate<23, 56>(state, b4l, b4h, d3l, d3h, m);
        RegTensor<uint32_t> u, v;
        Not(u, b1l, m);
        And(u, u, b2l, m);
        Xor(u, u, b0l, m);
        StoreAlign(next + 1920, u, m);
        if constexpr (Carry) {
            Xor(c0l, c0l, u, m);
        }
        Not(u, b2l, m);
        And(u, u, b3l, m);
        Xor(u, u, b1l, m);
        StoreAlign(next + 2048, u, m);
        if constexpr (Carry) {
            Xor(c1l, c1l, u, m);
        }
        Not(u, b3l, m);
        And(u, u, b4l, m);
        Xor(u, u, b2l, m);
        StoreAlign(next + 2176, u, m);
        if constexpr (Carry) {
            Xor(c2l, c2l, u, m);
        }
        Not(u, b4l, m);
        And(u, u, b0l, m);
        Xor(u, u, b3l, m);
        StoreAlign(next + 2304, u, m);
        if constexpr (Carry) {
            Xor(c3l, c3l, u, m);
        }
        Not(u, b0l, m);
        And(u, u, b1l, m);
        Xor(u, u, b4l, m);
        StoreAlign(next + 2432, u, m);
        if constexpr (Carry) {
            Xor(c4l, c4l, u, m);
        }
        Not(u, b1h, m);
        And(u, u, b2h, m);
        Xor(u, u, b0h, m);
        StoreAlign(next + 1984, u, m);
        if constexpr (Carry) {
            Xor(c0h, c0h, u, m);
        }
        Not(u, b2h, m);
        And(u, u, b3h, m);
        Xor(u, u, b1h, m);
        StoreAlign(next + 2112, u, m);
        if constexpr (Carry) {
            Xor(c1h, c1h, u, m);
        }
        Not(u, b3h, m);
        And(u, u, b4h, m);
        Xor(u, u, b2h, m);
        StoreAlign(next + 2240, u, m);
        if constexpr (Carry) {
            Xor(c2h, c2h, u, m);
        }
        Not(u, b4h, m);
        And(u, u, b0h, m);
        Xor(u, u, b3h, m);
        StoreAlign(next + 2368, u, m);
        if constexpr (Carry) {
            Xor(c3h, c3h, u, m);
        }
        Not(u, b0h, m);
        And(u, u, b1h, m);
        Xor(u, u, b4h, m);
        StoreAlign(next + 2496, u, m);
        if constexpr (Carry) {
            Xor(c4h, c4h, u, m);
        }
    }
    {
        RegTensor<uint32_t> b0l, b0h, b1l, b1h, b2l, b2h, b3l, b3h, b4l, b4h;
        RegisterPairRotate<2, 62>(state, b0l, b0h, d2l, d2h, m);
        RegisterPairRotate<8, 55>(state, b1l, b1h, d3l, d3h, m);
        RegisterPairRotate<14, 39>(state, b2l, b2h, d4l, d4h, m);
        RegisterPairRotate<15, 41>(state, b3l, b3h, d0l, d0h, m);
        RegisterPairRotate<21, 2>(state, b4l, b4h, d1l, d1h, m);
        RegTensor<uint32_t> u, v;
        Not(u, b1l, m);
        And(u, u, b2l, m);
        Xor(u, u, b0l, m);
        StoreAlign(next + 2560, u, m);
        if constexpr (Carry) {
            Xor(c0l, c0l, u, m);
        }
        Not(u, b2l, m);
        And(u, u, b3l, m);
        Xor(u, u, b1l, m);
        StoreAlign(next + 2688, u, m);
        if constexpr (Carry) {
            Xor(c1l, c1l, u, m);
        }
        Not(u, b3l, m);
        And(u, u, b4l, m);
        Xor(u, u, b2l, m);
        StoreAlign(next + 2816, u, m);
        if constexpr (Carry) {
            Xor(c2l, c2l, u, m);
        }
        Not(u, b4l, m);
        And(u, u, b0l, m);
        Xor(u, u, b3l, m);
        StoreAlign(next + 2944, u, m);
        if constexpr (Carry) {
            Xor(c3l, c3l, u, m);
        }
        Not(u, b0l, m);
        And(u, u, b1l, m);
        Xor(u, u, b4l, m);
        StoreAlign(next + 3072, u, m);
        if constexpr (Carry) {
            Xor(c4l, c4l, u, m);
        }
        Not(u, b1h, m);
        And(u, u, b2h, m);
        Xor(u, u, b0h, m);
        StoreAlign(next + 2624, u, m);
        if constexpr (Carry) {
            Xor(c0h, c0h, u, m);
        }
        Not(u, b2h, m);
        And(u, u, b3h, m);
        Xor(u, u, b1h, m);
        StoreAlign(next + 2752, u, m);
        if constexpr (Carry) {
            Xor(c1h, c1h, u, m);
        }
        Not(u, b3h, m);
        And(u, u, b4h, m);
        Xor(u, u, b2h, m);
        StoreAlign(next + 2880, u, m);
        if constexpr (Carry) {
            Xor(c2h, c2h, u, m);
        }
        Not(u, b4h, m);
        And(u, u, b0h, m);
        Xor(u, u, b3h, m);
        StoreAlign(next + 3008, u, m);
        if constexpr (Carry) {
            Xor(c3h, c3h, u, m);
        }
        Not(u, b0h, m);
        And(u, u, b1h, m);
        Xor(u, u, b4h, m);
        StoreAlign(next + 3136, u, m);
        if constexpr (Carry) {
            Xor(c4h, c4h, u, m);
        }
    }
    if constexpr (Carry) {
        StoreAlign(parity + 0, c0l, m);
        StoreAlign(parity + 64, c0h, m);
        StoreAlign(parity + 128, c1l, m);
        StoreAlign(parity + 192, c1h, m);
        StoreAlign(parity + 256, c2l, m);
        StoreAlign(parity + 320, c2h, m);
        StoreAlign(parity + 384, c3l, m);
        StoreAlign(parity + 448, c3h, m);
        StoreAlign(parity + 512, c4l, m);
        StoreAlign(parity + 576, c4h, m);
    }
    LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
}
template <bool Carry>
__simd_vf__ inline void RegisterPairRound(__ubuf__ uint32_t* state,
                                          __ubuf__ uint32_t* next,
                                          __ubuf__ uint32_t* rc,
                                          __ubuf__ uint32_t* parity) {
    RegisterPairRoundBody<Carry>(state, next, rc, parity);
}
template <int Rounds>
__simd_vf__ inline void RegisterPairBurst(__ubuf__ uint32_t* state,
                                          __ubuf__ uint32_t* next,
                                          __ubuf__ uint32_t* rc,
                                          __ubuf__ uint32_t* parity) {
#pragma nounroll
    for (uint16_t r = 0; r < Rounds; ++r) {
        RegisterPairRoundBody<false>(state, next, rc + 2 * r, parity);
        auto* previous = state;
        state = next;
        next = previous;
    }
}
} // namespace ascend_pqc
#endif
