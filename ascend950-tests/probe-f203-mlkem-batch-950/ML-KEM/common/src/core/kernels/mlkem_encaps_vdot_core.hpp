/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#pragma once
// FIPS 203 complete flow, shared by the AscendC kernel and differential tests.
// All large buffers live in caller-owned UB (ordinary RAM in host tests).
#include <stdint.h>
#ifndef PQC_MLKEM_FN
#define PQC_MLKEM_FN inline
#define PQC_MLKEM_MEM
#endif
namespace pqc_mlkem_device {
struct Workspace {
    int32_t s[4][256], t[4][256], r[4][256];
    int32_t a[256], b[256], acc[256], base_roots[128];
    uint8_t input[8192], output[8192], temp[2048];
    uint8_t rho[32], sigma[32], kr[64], hash[32], message[32], fallback[32];
};
struct Lane {
    uint32_t lo, hi;
};
PQC_MLKEM_FN Lane lx(Lane a, Lane b) {
    return {a.lo ^ b.lo, a.hi ^ b.hi};
}
PQC_MLKEM_FN Lane rot(Lane a, uint32_t n) {
    if (!n)
        return a;
    if (n == 32)
        return {a.hi, a.lo};
    if (n > 32) {
        Lane b = {a.hi, a.lo};
        a = b;
        n -= 32;
    }
    return {(a.lo << n) | (a.hi >> (32 - n)), (a.hi << n) | (a.lo >> (32 - n))};
}
PQC_MLKEM_FN void permutation(Lane a[25]) {
    const uint32_t lo[24] = {
        1,      0x8082, 0x808a,     0x80008000, 0x808b,     0x80000001, 0x80008081, 0x8009,
        0x8a,   0x88,   0x80008009, 0x8000000a, 0x8000808b, 0x8b,       0x8089,     0x8003,
        0x8002, 0x80,   0x800a,     0x8000000a, 0x80008081, 0x8080,     0x80000001, 0x80008008};
    const uint32_t hi[24] = {0,          0,          0x80000000, 0x80000000, 0,
                             0,          0x80000000, 0x80000000, 0,          0,
                             0,          0,          0,          0x80000000, 0x80000000,
                             0x80000000, 0x80000000, 0x80000000, 0,          0x80000000,
                             0x80000000, 0x80000000, 0,          0x80000000};
    const uint8_t rc[24] = {1,  3,  6,  10, 15, 21, 28, 36, 45, 55, 2,  14,
                            27, 41, 56, 8,  25, 43, 62, 18, 39, 61, 20, 44};
    const uint8_t pi[24] = {10, 7,  11, 17, 18, 3, 5,  16, 8,  21, 24, 4,
                            15, 23, 19, 13, 12, 2, 20, 14, 22, 9,  6,  1};
    for (int rd = 0; rd < 24; ++rd) {
        Lane c[5], d[5];
        for (int x = 0; x < 5; ++x)
            c[x] = lx(lx(lx(lx(a[x], a[x + 5]), a[x + 10]), a[x + 15]), a[x + 20]);
        for (int x = 0; x < 5; ++x)
            d[x] = lx(c[(x + 4) % 5], rot(c[(x + 1) % 5], 1));
        for (int i = 0; i < 25; ++i)
            a[i] = lx(a[i], d[i % 5]);
        Lane carried = a[1];
        for (int i = 0; i < 24; ++i) {
            Lane next = a[pi[i]];
            a[pi[i]] = rot(carried, rc[i]);
            carried = next;
        }
        for (int y = 0; y < 25; y += 5) {
            Lane row[5];
            for (int x = 0; x < 5; ++x)
                row[x] = a[y + x];
            for (int x = 0; x < 5; ++x)
                a[y + x] = {row[x].lo ^ ((~row[(x + 1) % 5].lo) & row[(x + 2) % 5].lo),
                            row[x].hi ^ ((~row[(x + 1) % 5].hi) & row[(x + 2) % 5].hi)};
        }
        a[0].lo ^= lo[rd];
        a[0].hi ^= hi[rd];
    }
}
struct ScalarPermutation {
    PQC_MLKEM_FN void permute(Lane a[25]) {
        permutation(a);
    }
    PQC_MLKEM_FN bool packedSampling() const {
        return true;
    }
    PQC_MLKEM_FN bool
    tryHash(PQC_MLKEM_MEM uint8_t*, int, const PQC_MLKEM_MEM uint8_t*, int, int, int) {
        return false;
    }
    PQC_MLKEM_FN bool tryHash2(PQC_MLKEM_MEM uint8_t*,
                               int,
                               const PQC_MLKEM_MEM uint8_t*,
                               int,
                               const PQC_MLKEM_MEM uint8_t*,
                               int,
                               int,
                               int) {
        return false;
    }
    PQC_MLKEM_FN bool tryNoise(PQC_MLKEM_MEM int32_t*, const PQC_MLKEM_MEM uint8_t*, int, int) {
        return false;
    }
    PQC_MLKEM_FN bool trySample(PQC_MLKEM_MEM int32_t*, const PQC_MLKEM_MEM uint8_t*, int, int) {
        return false;
    }
};
template <class Operators = ScalarPermutation>
struct Sponge {
    Operators ops;
    PQC_MLKEM_FN explicit Sponge(Operators op = Operators()) : ops(op) {}
    Lane state[25];
    int rate, pos;
    PQC_MLKEM_FN void init(int r) {
        rate = r;
        pos = 0;
        for (int i = 0; i < 25; ++i)
            state[i] = {0, 0};
    }
    PQC_MLKEM_FN void put(uint8_t b) {
        int word = pos / 8, shift = (pos % 4) * 8;
        if ((pos % 8) < 4)
            state[word].lo ^= uint32_t(b) << shift;
        else
            state[word].hi ^= uint32_t(b) << shift;
        if (++pos == rate) {
            ops.permute(state);
            pos = 0;
        }
    }
    PQC_MLKEM_FN void absorb(const PQC_MLKEM_MEM uint8_t* p, int n) {
        while (n > 0) {
            if (n >= 4 && !(pos & 3) && !(reinterpret_cast<uintptr_t>(p) & 3)) {
                const uint32_t v = *reinterpret_cast<const PQC_MLKEM_MEM uint32_t*>(p);
                if (pos & 4)
                    state[pos / 8].hi ^= v;
                else
                    state[pos / 8].lo ^= v;
                p += 4;
                n -= 4;
                pos += 4;
                if (pos == rate) {
                    ops.permute(state);
                    pos = 0;
                }
            } else {
                put(*p++);
                --n;
            }
        }
    }
    PQC_MLKEM_FN void finish(uint8_t suffix) {
        int word = pos / 8, shift = (pos % 4) * 8;
        if ((pos % 8) < 4)
            state[word].lo ^= uint32_t(suffix) << shift;
        else
            state[word].hi ^= uint32_t(suffix) << shift;
        state[(rate - 1) / 8].hi ^= 0x80000000U;
        ops.permute(state);
        pos = 0;
    }
    PQC_MLKEM_FN uint8_t get() {
        if (pos == rate) {
            ops.permute(state);
            pos = 0;
        }
        uint32_t v = (pos % 8) < 4 ? state[pos / 8].lo : state[pos / 8].hi;
        uint8_t b = uint8_t(v >> ((pos % 4) * 8));
        ++pos;
        return b;
    }
    PQC_MLKEM_FN uint32_t get24() {
        if (pos == rate) {
            ops.permute(state);
            pos = 0;
        }
        if (pos + 3 > rate) {
            uint32_t a = get(), b = get(), c = get();
            return a | (b << 8) | (c << 16);
        }
        const int word = pos >> 2, shift = (pos & 3) * 8;
        uint32_t v = (word & 1) ? state[word >> 1].hi : state[word >> 1].lo;
        v >>= shift;
        if (shift > 8) {
            uint32_t next = (word & 1) ? state[(word + 1) >> 1].lo : state[word >> 1].hi;
            v |= next << (32 - shift);
        }
        pos += 3;
        return v & 0xffffffU;
    }
    PQC_MLKEM_FN uint32_t get32() {
        if (pos == rate) {
            ops.permute(state);
            pos = 0;
        }
        uint32_t v = (pos & 4) ? state[pos >> 3].hi : state[pos >> 3].lo;
        pos += 4;
        return v;
    }
    PQC_MLKEM_FN void squeeze(PQC_MLKEM_MEM uint8_t* p, int n) {
        while (n > 0) {
            if (n >= 4 && !(pos & 3) && !(reinterpret_cast<uintptr_t>(p) & 3)) {
                if (pos == rate) {
                    ops.permute(state);
                    pos = 0;
                }
                *reinterpret_cast<PQC_MLKEM_MEM uint32_t*>(p) =
                    (pos & 4) ? state[pos / 8].hi : state[pos / 8].lo;
                p += 4;
                n -= 4;
                pos += 4;
            } else {
                *p++ = get();
                --n;
            }
        }
    }
};
PQC_MLKEM_FN int32_t mod(int32_t v) {
    int32_t r = v % 3329;
    return r + ((r >> 31) & 3329);
}
PQC_MLKEM_FN int32_t power(int32_t a, int n) {
    int32_t r = 1;
    for (; n; n >>= 1, a = mod(a * a))
        if (n & 1)
            r = mod(r * a);
    return r;
}
PQC_MLKEM_FN int br7(int n) {
    int r = 0;
    for (int i = 0; i < 7; ++i) {
        r = (r << 1) | (n & 1);
        n >>= 1;
    }
    return r;
}
PQC_MLKEM_FN void ntt(PQC_MLKEM_MEM int32_t* a) {
    int z = 1;
    for (int len = 128; len >= 2; len >>= 1)
        for (int start = 0; start < 256; start += 2 * len) {
            int32_t root = power(17, br7(z++));
            for (int j = start; j < start + len; ++j) {
                int32_t t = mod(root * a[j + len]), u = a[j];
                a[j] = mod(u + t);
                a[j + len] = mod(u - t);
            }
        }
}
PQC_MLKEM_FN void intt(PQC_MLKEM_MEM int32_t* a) {
    int z = 127;
    for (int len = 2; len <= 128; len <<= 1)
        for (int start = 0; start < 256; start += 2 * len) {
            int32_t root = power(17, br7(z--));
            for (int j = start; j < start + len; ++j) {
                int32_t u = a[j], v = a[j + len];
                a[j] = mod(u + v);
                a[j + len] = mod(root * (v - u));
            }
        }
    for (int j = 0; j < 256; ++j)
        a[j] = mod(a[j] * 3303); // inverse of 128
}
PQC_MLKEM_FN void muladd(PQC_MLKEM_MEM int32_t* acc,
                         const PQC_MLKEM_MEM int32_t* a,
                         const PQC_MLKEM_MEM int32_t* b,
                         const PQC_MLKEM_MEM int32_t* roots) {
    for (int i = 0; i < 128; ++i) {
        int32_t root = roots[i], a0 = a[2 * i], a1 = a[2 * i + 1], b0 = b[2 * i], b1 = b[2 * i + 1];
        acc[2 * i] = mod(acc[2 * i] + mod(a0 * b0) + mod(mod(a1 * b1) * root));
        acc[2 * i + 1] = mod(acc[2 * i + 1] + mod(a0 * b1) + mod(a1 * b0));
    }
}
PQC_MLKEM_FN void zero(PQC_MLKEM_MEM int32_t* a) {
    for (int i = 0; i < 256; ++i)
        a[i] = 0;
}
PQC_MLKEM_FN void copy(PQC_MLKEM_MEM uint8_t* out, const PQC_MLKEM_MEM uint8_t* in, int n) {
    if (!((reinterpret_cast<uintptr_t>(out) | reinterpret_cast<uintptr_t>(in)) & 3)) {
        for (; n >= 4; n -= 4, out += 4, in += 4)
            *reinterpret_cast<PQC_MLKEM_MEM uint32_t*>(out) =
                *reinterpret_cast<const PQC_MLKEM_MEM uint32_t*>(in);
    }
    for (int i = 0; i < n; ++i)
        out[i] = in[i];
}
template <class Operators>
PQC_MLKEM_FN void
hash(PQC_MLKEM_MEM uint8_t* out, int n, const PQC_MLKEM_MEM uint8_t* in, int len, Operators ops) {
    if (ops.tryHash(out, n, in, len, n == 64 ? 72 : 136, 6))
        return;
    Sponge<Operators> sp(ops);
    sp.init(n == 64 ? 72 : 136);
    sp.absorb(in, len);
    sp.finish(6);
    sp.squeeze(out, n);
}
template <class Operators = ScalarPermutation>
PQC_MLKEM_FN void hash2(PQC_MLKEM_MEM uint8_t* out,
                        int n,
                        const PQC_MLKEM_MEM uint8_t* a,
                        int na,
                        const PQC_MLKEM_MEM uint8_t* b,
                        int nb,
                        int rate,
                        int suffix,
                        Operators ops = Operators()) {
    if (ops.tryHash2(out, n, a, na, b, nb, rate, suffix))
        return;
    Sponge<Operators> sp(ops);
    sp.init(rate);
    sp.absorb(a, na);
    sp.absorb(b, nb);
    sp.finish(uint8_t(suffix));
    sp.squeeze(out, n);
}
template <class Operators>
PQC_MLKEM_FN void
sample(PQC_MLKEM_MEM int32_t* a, const PQC_MLKEM_MEM uint8_t* seed, int x, int y, Operators ops) {
    if (ops.trySample(a, seed, x, y))
        return;
    Sponge<Operators> sp(ops);
    sp.init(168);
    sp.absorb(seed, 32);
    sp.put(uint8_t(x));
    sp.put(uint8_t(y));
    sp.finish(31);
    if (ops.packedSampling()) {
        int j = 0;
        while (j < 256) {
            const uint32_t v = sp.get24();
            const int d0 = v & 4095, d1 = v >> 12;
            if (d0 < 3329)
                a[j++] = d0;
            if (j < 256 && d1 < 3329)
                a[j++] = d1;
        }
        return;
    }
    int j = 0;
    while (j < 256) {
        int b0 = sp.get(), b1 = sp.get(), b2 = sp.get();
        int d0 = b0 + 256 * (b1 & 15), d1 = (b1 >> 4) + 16 * b2;
        if (d0 < 3329)
            a[j++] = d0;
        if (j < 256 && d1 < 3329)
            a[j++] = d1;
    }
}
template <class Operators>
PQC_MLKEM_FN void noise(PQC_MLKEM_MEM int32_t* a,
                        const PQC_MLKEM_MEM uint8_t* seed,
                        int nonce,
                        int eta,
                        Operators ops) {
    if (ops.tryNoise(a, seed, nonce, eta))
        return;
    Sponge<Operators> sp(ops);
    sp.init(136);
    sp.absorb(seed, 32);
    sp.put(uint8_t(nonce));
    sp.finish(31);
    if (ops.packedSampling()) {
        if (eta == 2)
            for (int i = 0; i < 32; ++i) {
                const uint32_t t = sp.get32(), d = (t & 0x55555555U) + ((t >> 1) & 0x55555555U);
                for (int j = 0; j < 8; ++j) {
                    const int v = int((d >> (4 * j)) & 3) - int((d >> (4 * j + 2)) & 3);
                    a[8 * i + j] = v + ((v >> 31) & 3329);
                }
            }
        else
            for (int i = 0; i < 64; ++i) {
                const uint32_t t = sp.get24(), d = (t & 0x249249U) + ((t >> 1) & 0x249249U) +
                                                   ((t >> 2) & 0x249249U);
                for (int j = 0; j < 4; ++j) {
                    const int v = int((d >> (6 * j)) & 7) - int((d >> (6 * j + 3)) & 7);
                    a[4 * i + j] = v + ((v >> 31) & 3329);
                }
            }
        return;
    }
    uint32_t buf = 0;
    int available = 0;
    for (int i = 0; i < 256; ++i) {
        while (available < 2 * eta) {
            buf |= uint32_t(sp.get()) << available;
            available += 8;
        }
        int v = 0;
        for (int j = 0; j < eta; ++j)
            v += int((buf >> j) & 1) - int((buf >> (eta + j)) & 1);
        a[i] = mod(v);
        buf >>= 2 * eta;
        available -= 2 * eta;
    }
}
PQC_MLKEM_FN void
encode(PQC_MLKEM_MEM uint8_t* out, const PQC_MLKEM_MEM int32_t* a, int bits, bool compressed) {
    uint32_t buf = 0;
    int have = 0, n = 0;
    for (int i = 0; i < 256; ++i) {
        uint32_t v = uint32_t(mod(a[i]));
        if (compressed)
            v = (((v << bits) + 1664) / 3329) & ((1U << bits) - 1);
        buf |= v << have;
        have += bits;
        while (have >= 8) {
            out[n++] = uint8_t(buf);
            buf >>= 8;
            have -= 8;
        }
    }
}
PQC_MLKEM_FN int
decode(PQC_MLKEM_MEM int32_t* a, const PQC_MLKEM_MEM uint8_t* in, int bits, bool compressed) {
    uint32_t buf = 0;
    int have = 0, n = 0, bad = 0;
    for (int i = 0; i < 256; ++i) {
        while (have < bits) {
            buf |= uint32_t(in[n++]) << have;
            have += 8;
        }
        uint32_t v = buf & ((1U << bits) - 1);
        buf >>= bits;
        have -= bits;
        if (compressed)
            a[i] = int32_t((v * 3329 + (1U << (bits - 1))) >> bits);
        else {
            bad |= int(v >= 3329);
            a[i] = mod(int32_t(v));
        }
    }
    return bad;
}
struct ScalarOperators : ScalarPermutation {
    PQC_MLKEM_FN bool
    tryMatrixProduct(PQC_MLKEM_MEM int32_t*, const PQC_MLKEM_MEM int32_t*, int, bool) {
        return false;
    }
    PQC_MLKEM_FN bool tryVectorProduct(PQC_MLKEM_MEM int32_t*,
                                       const PQC_MLKEM_MEM int32_t*,
                                       const PQC_MLKEM_MEM int32_t*,
                                       int) {
        return false;
    }
    PQC_MLKEM_FN void transform(PQC_MLKEM_MEM int32_t* a, bool inverse) {
        if (inverse)
            intt(a);
        else
            ntt(a);
    }
    PQC_MLKEM_FN void multiply(PQC_MLKEM_MEM int32_t* acc,
                               const PQC_MLKEM_MEM int32_t* a,
                               const PQC_MLKEM_MEM int32_t* b,
                               const PQC_MLKEM_MEM int32_t* roots) {
        muladd(acc, a, b, roots);
    }
    PQC_MLKEM_FN bool needsScalarBaseRoots() const {
        return true;
    }
    PQC_MLKEM_FN void
    pack(PQC_MLKEM_MEM uint8_t* out, const PQC_MLKEM_MEM int32_t* a, int bits, bool compressed) {
        encode(out, a, bits, compressed);
    }
    PQC_MLKEM_FN int
    unpack(PQC_MLKEM_MEM int32_t* a, const PQC_MLKEM_MEM uint8_t* in, int bits, bool compressed) {
        return decode(a, in, bits, compressed);
    }
    PQC_MLKEM_FN void
    copyBytes(PQC_MLKEM_MEM uint8_t* out, const PQC_MLKEM_MEM uint8_t* in, int n) {
        copy(out, in, n);
    }
    PQC_MLKEM_FN uint32_t different(const PQC_MLKEM_MEM uint8_t* a,
                                    const PQC_MLKEM_MEM uint8_t* b,
                                    int n) {
        uint32_t d = 0;
        for (int i = 0; i < n; ++i)
            d |= a[i] ^ b[i];
        return d;
    }
    PQC_MLKEM_FN void clearPoly(PQC_MLKEM_MEM int32_t* a) {
        zero(a);
    }
    PQC_MLKEM_FN void
    addPoly(PQC_MLKEM_MEM int32_t* a, const PQC_MLKEM_MEM int32_t* b, bool subtract = false) {
        for (int n = 0; n < 256; ++n)
            a[n] = mod(a[n] + (subtract ? -b[n] : b[n]));
    }
    PQC_MLKEM_FN void addMessage(PQC_MLKEM_MEM int32_t* a,
                                 const PQC_MLKEM_MEM int32_t* b,
                                 const PQC_MLKEM_MEM uint8_t* m) {
        for (int n = 0; n < 256; ++n)
            a[n] = mod(a[n] + b[n] + 1665 * ((m[n / 8] >> (n % 8)) & 1));
    }
};
template <class Operators = ScalarOperators>
class Engine {
    Operators ops;
    PQC_MLKEM_MEM Workspace* w;
    int k, eta, du, dv, pkbytes, ctbytes;

public:
    PQC_MLKEM_FN Engine(PQC_MLKEM_MEM Workspace* work, int level, Operators op = Operators())
        : ops(op), w(work) {
        const int32_t roots[128] = {
            17,   3312, 2761, 568,  583,  2746, 2649, 680,  1637, 1692, 723,  2606, 2288,
            1041, 1100, 2229, 1409, 1920, 2662, 667,  3281, 48,   233,  3096, 756,  2573,
            2156, 1173, 3015, 314,  3050, 279,  1703, 1626, 1651, 1678, 2789, 540,  1789,
            1540, 1847, 1482, 952,  2377, 1461, 1868, 2687, 642,  939,  2390, 2308, 1021,
            2437, 892,  2388, 941,  733,  2596, 2337, 992,  268,  3061, 641,  2688, 1584,
            1745, 2298, 1031, 2037, 1292, 3220, 109,  375,  2954, 2549, 780,  2090, 1239,
            1645, 1684, 1063, 2266, 319,  3010, 2773, 556,  757,  2572, 2099, 1230, 561,
            2768, 2466, 863,  2594, 735,  2804, 525,  1092, 2237, 403,  2926, 1026, 2303,
            1143, 2186, 2150, 1179, 2775, 554,  886,  2443, 1722, 1607, 1212, 2117, 1874,
            1455, 1029, 2300, 2110, 1219, 2935, 394,  885,  2444, 2154, 1175};
        if (ops.needsScalarBaseRoots())
            for (int i = 0; i < 128; ++i)
                w->base_roots[i] = roots[i];
        k = level == 512 ? 2 : level == 768 ? 3 : 4;
        eta = k == 2 ? 3 : 2;
        du = k == 4 ? 11 : 10;
        dv = k == 4 ? 5 : 4;
        pkbytes = 384 * k + 32;
        ctbytes = 32 * (du * k + dv);
    }
    PQC_MLKEM_FN void pke_encrypt(PQC_MLKEM_MEM uint8_t* ct,
                                  const PQC_MLKEM_MEM uint8_t* pk,
                                  const PQC_MLKEM_MEM uint8_t* m,
                                  const PQC_MLKEM_MEM uint8_t* seed) {
        for (int j = 0; j < k; ++j) {
            noise(w->r[j], seed, j, eta, ops);
            ops.transform(w->r[j], false);
            ops.unpack(w->t[j], pk + 384 * j, 12, false);
        }
        for (int i = 0; i < k; ++i) {
            ops.clearPoly(w->acc);
            if (!ops.tryMatrixProduct(w->acc, w->r[0], i, false))
                for (int j = 0; j < k; ++j) {
                    sample(w->a, pk + 384 * k, i, j, ops);
                    ops.multiply(w->acc, w->a, w->r[j], w->base_roots);
                }
            ops.transform(w->acc, true);
            noise(w->b, seed, k + i, 2, ops);
            ops.addPoly(w->acc, w->b);
            ops.pack(ct + 32 * du * i, w->acc, du, true);
        }
        ops.clearPoly(w->acc);
        if (!ops.tryVectorProduct(w->acc, w->t[0], w->r[0], k))
            for (int j = 0; j < k; ++j)
                ops.multiply(w->acc, w->t[j], w->r[j], w->base_roots);
        ops.transform(w->acc, true);
        noise(w->b, seed, 2 * k, 2, ops);
        ops.addMessage(w->acc, w->b, m);
        ops.pack(ct + 32 * du * k, w->acc, dv, true);
    }
    PQC_MLKEM_FN void pke_decrypt(PQC_MLKEM_MEM uint8_t* m,
                                  const PQC_MLKEM_MEM uint8_t* ct,
                                  const PQC_MLKEM_MEM uint8_t* sk) {
        ops.clearPoly(w->acc);
        for (int j = 0; j < k; ++j) {
            ops.unpack(w->a, ct + 32 * du * j, du, true);
            ops.transform(w->a, false);
            ops.unpack(w->b, sk + 384 * j, 12, false);
            ops.multiply(w->acc, w->a, w->b, w->base_roots);
        }
        ops.transform(w->acc, true);
        ops.unpack(w->a, ct + 32 * du * k, dv, true);
        ops.addPoly(w->a, w->acc, true);
        ops.pack(m, w->a, 1, true);
    }
    PQC_MLKEM_FN int keygen(PQC_MLKEM_MEM uint8_t* pk,
                            PQC_MLKEM_MEM uint8_t* sk,
                            const PQC_MLKEM_MEM uint8_t* coins) {
        w->temp[0] = uint8_t(k);
        hash2(w->rho, 64, coins, 32, w->temp, 1, 72, 6, ops);
        for (int j = 0; j < k; ++j) {
            noise(w->s[j], w->sigma, j, eta, ops);
            ops.transform(w->s[j], false);
            ops.pack(sk + 384 * j, w->s[j], 12, false);
        }
        for (int i = 0; i < k; ++i) {
            ops.clearPoly(w->acc);
            if (!ops.tryMatrixProduct(w->acc, w->s[0], i, true))
                for (int j = 0; j < k; ++j) {
                    sample(w->a, w->rho, j, i, ops);
                    ops.multiply(w->acc, w->a, w->s[j], w->base_roots);
                }
            noise(w->b, w->sigma, k + i, eta, ops);
            ops.transform(w->b, false);
            ops.addPoly(w->acc, w->b);
            ops.pack(pk + 384 * i, w->acc, 12, false);
        }
        ops.copyBytes(pk + 384 * k, w->rho, 32);
        ops.copyBytes(sk + 384 * k, pk, pkbytes);
        hash(sk + 384 * k + pkbytes, 32, pk, pkbytes, ops);
        ops.copyBytes(sk + 384 * k + pkbytes + 32, coins + 32, 32);
        return 0;
    }
    PQC_MLKEM_FN int encaps(PQC_MLKEM_MEM uint8_t* ct,
                            PQC_MLKEM_MEM uint8_t* ss,
                            const PQC_MLKEM_MEM uint8_t* pk,
                            const PQC_MLKEM_MEM uint8_t* coins) {
        int bad = 0;
        for (int j = 0; j < k; ++j)
            bad |= ops.unpack(w->a, pk + 384 * j, 12, false);
        if (bad)
            return 1;
        hash(w->hash, 32, pk, pkbytes, ops);
        hash2(w->kr, 64, coins, 32, w->hash, 32, 72, 6, ops);
        pke_encrypt(ct, pk, coins, w->kr + 32);
        ops.copyBytes(ss, w->kr, 32);
        return 0;
    }
    PQC_MLKEM_FN int decaps(PQC_MLKEM_MEM uint8_t* ss,
                            const PQC_MLKEM_MEM uint8_t* ct,
                            const PQC_MLKEM_MEM uint8_t* sk) {
        const PQC_MLKEM_MEM uint8_t* pk = sk + 384 * k;
        hash(w->hash, 32, pk, pkbytes, ops);
        uint32_t bad = ops.different(w->hash, sk + 384 * k + pkbytes, 32);
        if (bad)
            return 2;
        pke_decrypt(w->message, ct, sk);
        hash2(w->kr, 64, w->message, 32, w->hash, 32, 72, 6, ops);
        pke_encrypt(w->temp, pk, w->message, w->kr + 32);
        hash2(w->fallback, 32, sk + 384 * k + pkbytes + 32, 32, ct, ctbytes, 136, 31, ops);
        uint32_t diff = ops.different(ct, w->temp, ctbytes);
        uint32_t nonzero = (diff | (0U - diff)) >> 31, mask = 0U - nonzero;
        for (int j = 0; j < 32; ++j)
            ss[j] = uint8_t((w->kr[j] & ~mask) | (w->fallback[j] & mask));
        return 0; // Invalid ciphertexts return an implicit-rejection secret.
    }
};
} // namespace pqc_mlkem_device
