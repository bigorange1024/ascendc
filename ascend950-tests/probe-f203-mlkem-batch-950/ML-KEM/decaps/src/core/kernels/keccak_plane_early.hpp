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
// 2560 bytes of parity scratch follow the temporary state.
__simd_vf__ inline void PqcPlaneInit(__ubuf__ uint32_t* state, __ubuf__ uint32_t* parity) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<uint32_t>();
    RegTensor<uint32_t> lo, hi;
    KeccakColumn64<0>(state, lo, hi, m);
    StoreAlign(parity + 0, lo, m);
    StoreAlign(parity + 64, hi, m);
    KeccakColumn64<1>(state, lo, hi, m);
    StoreAlign(parity + 128, lo, m);
    StoreAlign(parity + 192, hi, m);
    KeccakColumn64<2>(state, lo, hi, m);
    StoreAlign(parity + 256, lo, m);
    StoreAlign(parity + 320, hi, m);
    KeccakColumn64<3>(state, lo, hi, m);
    StoreAlign(parity + 384, lo, m);
    StoreAlign(parity + 448, hi, m);
    KeccakColumn64<4>(state, lo, hi, m);
    StoreAlign(parity + 512, lo, m);
    StoreAlign(parity + 576, hi, m);
}
#if PQC_BATCH_PERMUTATION_MODE == 9
__simd_callee__
#else
__simd_vf__
#endif
    inline void
    PqcPlaneRound(__ubuf__ uint32_t* state,
                  __ubuf__ uint32_t* next,
                  __ubuf__ uint32_t* rc,
                  __ubuf__ uint32_t* parity) {
    using namespace AscendC::Reg;
    MaskReg m = CreateMask<uint32_t>();
    RegTensor<uint32_t> d0l, d0h, d1l, d1h, d2l, d2h, d3l, d3h, d4l, d4h;
    {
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
    }
    LocalMemBar<MemType::VEC_LOAD, MemType::VEC_STORE>();
#pragma unroll
    for (uint16_t half = 0; half < 2; ++half) {
        RegTensor<uint32_t> c0, c1, c2, c3, c4;
        Duplicate(c0, 0U);
        Duplicate(c1, 0U);
        Duplicate(c2, 0U);
        Duplicate(c3, 0U);
        Duplicate(c4, 0U);
        {
            RegTensor<uint32_t> a, b, c, d, e, u, v, w, dl, dh;
            if (half == 0) {
                dl = d0l;
                dh = d0h;
            } else {
                dl = d0h;
                dh = d0l;
            }
            LoadAlign(u, state + 0 + half * 64);
            Xor(u, u, dl, m);
            a = u;
            if (half == 0) {
                dl = d1l;
                dh = d1h;
            } else {
                dl = d1h;
                dh = d1l;
            }
            LoadAlign(u, state + 768 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 768 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(12), m);
            ShiftRights(v, v, int16_t(20), m);
            Or(b, u, v, m);
            if (half == 0) {
                dl = d2l;
                dh = d2h;
            } else {
                dl = d2h;
                dh = d2l;
            }
            LoadAlign(u, state + 1536 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 1536 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(11), m);
            ShiftRights(v, v, int16_t(21), m);
            Or(c, u, v, m);
            if (half == 0) {
                dl = d3l;
                dh = d3h;
            } else {
                dl = d3h;
                dh = d3l;
            }
            LoadAlign(u, state + 2304 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 2304 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(21), m);
            ShiftRights(v, v, int16_t(11), m);
            Or(d, u, v, m);
            if (half == 0) {
                dl = d4l;
                dh = d4h;
            } else {
                dl = d4h;
                dh = d4l;
            }
            LoadAlign(u, state + 3072 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 3072 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(14), m);
            ShiftRights(v, v, int16_t(18), m);
            Or(e, u, v, m);
            Not(u, b, m);
            And(u, u, c, m);
            Xor(u, u, a, m);
            LoadAlign<uint32_t, LoadDist::DIST_BRC_B32>(v, rc + half);
            Xor(u, u, v, m);
            StoreAlign(next + 0 + half * 64, u, m);
            Xor(c0, c0, u, m);
            Not(u, c, m);
            And(u, u, d, m);
            Xor(u, u, b, m);
            StoreAlign(next + 128 + half * 64, u, m);
            Xor(c1, c1, u, m);
            Not(u, d, m);
            And(u, u, e, m);
            Xor(u, u, c, m);
            StoreAlign(next + 256 + half * 64, u, m);
            Xor(c2, c2, u, m);
            Not(u, e, m);
            And(u, u, a, m);
            Xor(u, u, d, m);
            StoreAlign(next + 384 + half * 64, u, m);
            Xor(c3, c3, u, m);
            Not(u, a, m);
            And(u, u, b, m);
            Xor(u, u, e, m);
            StoreAlign(next + 512 + half * 64, u, m);
            Xor(c4, c4, u, m);
            LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
        }
        {
            RegTensor<uint32_t> a, b, c, d, e, u, v, w, dl, dh;
            if (half == 0) {
                dl = d3l;
                dh = d3h;
            } else {
                dl = d3h;
                dh = d3l;
            }
            LoadAlign(u, state + 384 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 384 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(28), m);
            ShiftRights(v, v, int16_t(4), m);
            Or(a, u, v, m);
            if (half == 0) {
                dl = d4l;
                dh = d4h;
            } else {
                dl = d4h;
                dh = d4l;
            }
            LoadAlign(u, state + 1152 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 1152 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(20), m);
            ShiftRights(v, v, int16_t(12), m);
            Or(b, u, v, m);
            if (half == 0) {
                dl = d0l;
                dh = d0h;
            } else {
                dl = d0h;
                dh = d0l;
            }
            LoadAlign(u, state + 1280 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 1280 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(3), m);
            ShiftRights(v, v, int16_t(29), m);
            Or(c, u, v, m);
            if (half == 0) {
                dl = d1l;
                dh = d1h;
            } else {
                dl = d1h;
                dh = d1l;
            }
            LoadAlign(u, state + 2048 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 2048 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(13), m);
            ShiftRights(v, v, int16_t(19), m);
            Or(d, u, v, m);
            if (half == 0) {
                dl = d2l;
                dh = d2h;
            } else {
                dl = d2h;
                dh = d2l;
            }
            LoadAlign(u, state + 2816 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 2816 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(29), m);
            ShiftRights(v, v, int16_t(3), m);
            Or(e, u, v, m);
            Not(u, b, m);
            And(u, u, c, m);
            Xor(u, u, a, m);
            StoreAlign(next + 640 + half * 64, u, m);
            Xor(c0, c0, u, m);
            Not(u, c, m);
            And(u, u, d, m);
            Xor(u, u, b, m);
            StoreAlign(next + 768 + half * 64, u, m);
            Xor(c1, c1, u, m);
            Not(u, d, m);
            And(u, u, e, m);
            Xor(u, u, c, m);
            StoreAlign(next + 896 + half * 64, u, m);
            Xor(c2, c2, u, m);
            Not(u, e, m);
            And(u, u, a, m);
            Xor(u, u, d, m);
            StoreAlign(next + 1024 + half * 64, u, m);
            Xor(c3, c3, u, m);
            Not(u, a, m);
            And(u, u, b, m);
            Xor(u, u, e, m);
            StoreAlign(next + 1152 + half * 64, u, m);
            Xor(c4, c4, u, m);
            LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
        }
        {
            RegTensor<uint32_t> a, b, c, d, e, u, v, w, dl, dh;
            if (half == 0) {
                dl = d1l;
                dh = d1h;
            } else {
                dl = d1h;
                dh = d1l;
            }
            LoadAlign(u, state + 128 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 128 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(1), m);
            ShiftRights(v, v, int16_t(31), m);
            Or(a, u, v, m);
            if (half == 0) {
                dl = d2l;
                dh = d2h;
            } else {
                dl = d2h;
                dh = d2l;
            }
            LoadAlign(u, state + 896 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 896 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(6), m);
            ShiftRights(v, v, int16_t(26), m);
            Or(b, u, v, m);
            if (half == 0) {
                dl = d3l;
                dh = d3h;
            } else {
                dl = d3h;
                dh = d3l;
            }
            LoadAlign(u, state + 1664 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 1664 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(25), m);
            ShiftRights(v, v, int16_t(7), m);
            Or(c, u, v, m);
            if (half == 0) {
                dl = d4l;
                dh = d4h;
            } else {
                dl = d4h;
                dh = d4l;
            }
            LoadAlign(u, state + 2432 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 2432 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(8), m);
            ShiftRights(v, v, int16_t(24), m);
            Or(d, u, v, m);
            if (half == 0) {
                dl = d0l;
                dh = d0h;
            } else {
                dl = d0h;
                dh = d0l;
            }
            LoadAlign(u, state + 2560 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 2560 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(18), m);
            ShiftRights(v, v, int16_t(14), m);
            Or(e, u, v, m);
            Not(u, b, m);
            And(u, u, c, m);
            Xor(u, u, a, m);
            StoreAlign(next + 1280 + half * 64, u, m);
            Xor(c0, c0, u, m);
            Not(u, c, m);
            And(u, u, d, m);
            Xor(u, u, b, m);
            StoreAlign(next + 1408 + half * 64, u, m);
            Xor(c1, c1, u, m);
            Not(u, d, m);
            And(u, u, e, m);
            Xor(u, u, c, m);
            StoreAlign(next + 1536 + half * 64, u, m);
            Xor(c2, c2, u, m);
            Not(u, e, m);
            And(u, u, a, m);
            Xor(u, u, d, m);
            StoreAlign(next + 1664 + half * 64, u, m);
            Xor(c3, c3, u, m);
            Not(u, a, m);
            And(u, u, b, m);
            Xor(u, u, e, m);
            StoreAlign(next + 1792 + half * 64, u, m);
            Xor(c4, c4, u, m);
            LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
        }
        {
            RegTensor<uint32_t> a, b, c, d, e, u, v, w, dl, dh;
            if (half == 0) {
                dl = d4l;
                dh = d4h;
            } else {
                dl = d4h;
                dh = d4l;
            }
            LoadAlign(u, state + 512 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 512 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(27), m);
            ShiftRights(v, v, int16_t(5), m);
            Or(a, u, v, m);
            if (half == 0) {
                dl = d0l;
                dh = d0h;
            } else {
                dl = d0h;
                dh = d0l;
            }
            LoadAlign(u, state + 640 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 640 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(4), m);
            ShiftRights(v, v, int16_t(28), m);
            Or(b, u, v, m);
            if (half == 0) {
                dl = d1l;
                dh = d1h;
            } else {
                dl = d1h;
                dh = d1l;
            }
            LoadAlign(u, state + 1408 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 1408 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(10), m);
            ShiftRights(v, v, int16_t(22), m);
            Or(c, u, v, m);
            if (half == 0) {
                dl = d2l;
                dh = d2h;
            } else {
                dl = d2h;
                dh = d2l;
            }
            LoadAlign(u, state + 2176 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 2176 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(15), m);
            ShiftRights(v, v, int16_t(17), m);
            Or(d, u, v, m);
            if (half == 0) {
                dl = d3l;
                dh = d3h;
            } else {
                dl = d3h;
                dh = d3l;
            }
            LoadAlign(u, state + 2944 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 2944 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(24), m);
            ShiftRights(v, v, int16_t(8), m);
            Or(e, u, v, m);
            Not(u, b, m);
            And(u, u, c, m);
            Xor(u, u, a, m);
            StoreAlign(next + 1920 + half * 64, u, m);
            Xor(c0, c0, u, m);
            Not(u, c, m);
            And(u, u, d, m);
            Xor(u, u, b, m);
            StoreAlign(next + 2048 + half * 64, u, m);
            Xor(c1, c1, u, m);
            Not(u, d, m);
            And(u, u, e, m);
            Xor(u, u, c, m);
            StoreAlign(next + 2176 + half * 64, u, m);
            Xor(c2, c2, u, m);
            Not(u, e, m);
            And(u, u, a, m);
            Xor(u, u, d, m);
            StoreAlign(next + 2304 + half * 64, u, m);
            Xor(c3, c3, u, m);
            Not(u, a, m);
            And(u, u, b, m);
            Xor(u, u, e, m);
            StoreAlign(next + 2432 + half * 64, u, m);
            Xor(c4, c4, u, m);
            LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
        }
        {
            RegTensor<uint32_t> a, b, c, d, e, u, v, w, dl, dh;
            if (half == 0) {
                dl = d2l;
                dh = d2h;
            } else {
                dl = d2h;
                dh = d2l;
            }
            LoadAlign(u, state + 256 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 256 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(30), m);
            ShiftRights(v, v, int16_t(2), m);
            Or(a, u, v, m);
            if (half == 0) {
                dl = d3l;
                dh = d3h;
            } else {
                dl = d3h;
                dh = d3l;
            }
            LoadAlign(u, state + 1024 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 1024 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(23), m);
            ShiftRights(v, v, int16_t(9), m);
            Or(b, u, v, m);
            if (half == 0) {
                dl = d4l;
                dh = d4h;
            } else {
                dl = d4h;
                dh = d4l;
            }
            LoadAlign(u, state + 1792 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 1792 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(7), m);
            ShiftRights(v, v, int16_t(25), m);
            Or(c, u, v, m);
            if (half == 0) {
                dl = d0l;
                dh = d0h;
            } else {
                dl = d0h;
                dh = d0l;
            }
            LoadAlign(u, state + 1920 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 1920 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            w = u;
            u = v;
            v = w;
            ShiftLefts(u, u, int16_t(9), m);
            ShiftRights(v, v, int16_t(23), m);
            Or(d, u, v, m);
            if (half == 0) {
                dl = d1l;
                dh = d1h;
            } else {
                dl = d1h;
                dh = d1l;
            }
            LoadAlign(u, state + 2688 + half * 64);
            Xor(u, u, dl, m);
            LoadAlign(v, state + 2688 + (half ^ 1) * 64);
            Xor(v, v, dh, m);
            ShiftLefts(u, u, int16_t(2), m);
            ShiftRights(v, v, int16_t(30), m);
            Or(e, u, v, m);
            Not(u, b, m);
            And(u, u, c, m);
            Xor(u, u, a, m);
            StoreAlign(next + 2560 + half * 64, u, m);
            Xor(c0, c0, u, m);
            Not(u, c, m);
            And(u, u, d, m);
            Xor(u, u, b, m);
            StoreAlign(next + 2688 + half * 64, u, m);
            Xor(c1, c1, u, m);
            Not(u, d, m);
            And(u, u, e, m);
            Xor(u, u, c, m);
            StoreAlign(next + 2816 + half * 64, u, m);
            Xor(c2, c2, u, m);
            Not(u, e, m);
            And(u, u, a, m);
            Xor(u, u, d, m);
            StoreAlign(next + 2944 + half * 64, u, m);
            Xor(c3, c3, u, m);
            Not(u, a, m);
            And(u, u, b, m);
            Xor(u, u, e, m);
            StoreAlign(next + 3072 + half * 64, u, m);
            Xor(c4, c4, u, m);
            LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
        }
        StoreAlign(parity + 0 + half * 64, c0, m);
        StoreAlign(parity + 128 + half * 64, c1, m);
        StoreAlign(parity + 256 + half * 64, c2, m);
        StoreAlign(parity + 384 + half * 64, c3, m);
        StoreAlign(parity + 512 + half * 64, c4, m);
    }
}
#if PQC_BATCH_PERMUTATION_MODE == 9
// Use one non-unrolled round body rather than two expanded copies. Only UB
// pointers and the round index cross the back edge, limiting the compiler's
// opportunity to keep first-round vector temporaries live into the second.
// The VF back-edge range and stack allocation still require device checks.
__simd_vf__ inline void PqcPlaneTwoRounds(__ubuf__ uint32_t* state,
                                          __ubuf__ uint32_t* temp,
                                          __ubuf__ uint32_t* rc,
                                          __ubuf__ uint32_t* parity) {
    using namespace AscendC::Reg;
    auto* current = state;
    auto* next = temp;
#pragma nounroll
    for (uint16_t round = 0; round < 2; ++round) {
        PqcPlaneRound(current, next, rc + 2 * round, parity);
        LocalMemBar<MemType::VEC_STORE, MemType::VEC_LOAD>();
        auto* swap = current;
        current = next;
        next = swap;
    }
}
// Retain the single-round driver as an ablation when this header is compiled
// in mode 9; asc_vf_call must still target a VF rather than the callee body.
__simd_vf__ inline void PqcPlaneSingleRound(__ubuf__ uint32_t* state,
                                            __ubuf__ uint32_t* next,
                                            __ubuf__ uint32_t* rc,
                                            __ubuf__ uint32_t* parity) {
    PqcPlaneRound(state, next, rc, parity);
}
__aicore__ inline void PqcPlanePairPermutation(__ubuf__ uint32_t* state,
                                               __ubuf__ uint32_t* temp,
                                               __ubuf__ uint32_t* constants) {
    auto* parity = temp + 3200;
    asc_vf_call<PqcPlaneInit>(state, parity);
    AscendC::PipeBarrier<PIPE_V>();
#pragma nounroll
    for (uint32_t r = 0; r < 24; r += 2) {
        asc_vf_call<PqcPlaneTwoRounds>(state, temp, constants + 2 * r, parity);
        AscendC::PipeBarrier<PIPE_V>();
    }
}
#endif
template <bool HalfRows = true>
__aicore__ inline void PqcPlanePermutation(__ubuf__ uint32_t* state,
                                           __ubuf__ uint32_t* temp,
                                           __ubuf__ uint32_t* constants) {
    auto* parity = temp + 3200;
    asc_vf_call<PqcPlaneInit>(state, parity);
    AscendC::PipeBarrier<PIPE_V>();
#pragma nounroll
    for (uint32_t r = 0; r < 24; r += 2) {
#if PQC_BATCH_PERMUTATION_MODE == 9
        asc_vf_call<PqcPlaneSingleRound>(state, temp, constants + 2 * r, parity);
        AscendC::PipeBarrier<PIPE_V>();
        asc_vf_call<PqcPlaneSingleRound>(temp, state, constants + 2 * r + 2, parity);
        AscendC::PipeBarrier<PIPE_V>();
#else
        asc_vf_call<PqcPlaneRound>(state, temp, constants + 2 * r, parity);
        AscendC::PipeBarrier<PIPE_V>();
        asc_vf_call<PqcPlaneRound>(temp, state, constants + 2 * r + 2, parity);
        AscendC::PipeBarrier<PIPE_V>();
#endif
    }
}
} // namespace ascend_pqc
#endif
