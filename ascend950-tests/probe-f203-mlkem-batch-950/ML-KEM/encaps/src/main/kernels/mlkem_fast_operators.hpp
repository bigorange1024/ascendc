/**
 * ML-KEM 快速路径算子拼装（NTT/basemul/编码的内联调度）。
 *
 * encaps_main 在 PQC_MLKEM_FAST_KERNEL 下依赖本头。
 */
#pragma once
// Included after DeviceOperators, inside its anonymous namespace.
struct DeviceFastOperators : DeviceOperators {
    AscendC::LocalTensor<uint8_t> hashInput, hashOutput;
    bool fusedHash = false, vectorCodec = false, vectorSample = false, naturalBase = false;
    GM_ADDR matrix = nullptr;
    int matrixK = 0;
    GM_ADDR noise = nullptr;
    bool noiseNtt = false;
    int baseReduction = 0;
    __ubuf__ int32_t* matrixLocal = nullptr;
    bool deferPkHash = false;
    GM_ADDR cachedKeygenRho = nullptr;
    GM_ADDR cachedKeygenSigma = nullptr;
    __aicore__ inline bool
    tryMatrixProduct(__ubuf__ int32_t* acc, const __ubuf__ int32_t* vec, int row, bool transpose) {
#if PQC_MLKEM_FUSED_DOT
        if (matrixLocal && vectorBase && naturalBase) {
            ascend_pqc::MlKemMatrixDotVF<>(acc,
                                           matrixLocal,
                                           (__ubuf__ int32_t*) vec,
                                           (__ubuf__ int32_t*) baseTables[512].GetPhyAddr(),
                                           matrixK,
                                           row,
                                           transpose);
            AscendC::PipeBarrier<PIPE_ALL>();
            return true;
        }
#endif
        return false;
    }
    GM_ADDR cachedPkHash = nullptr;
    GM_ADDR cachedFallback = nullptr;
    __aicore__ inline void readHash(__ubuf__ uint8_t* out, GM_ADDR cached) {
        AscendC::GlobalTensor<uint32_t> src;
        src.SetGlobalBuffer((__gm__ uint32_t*) cached);
        AscendC::DataCopy(hashOutput.ReinterpretCast<uint32_t>(), src, 8);
        AscendC::PipeBarrier<PIPE_ALL>();
        copyWords(out, (__ubuf__ uint8_t*) hashOutput.GetPhyAddr(), 32);
    }
    __aicore__ inline void transform(__ubuf__ int32_t* a, bool inverse) {
        if (noiseNtt && !inverse)
            return;
        DeviceOperators::transform(a, inverse);
    }
    __aicore__ inline void copyWords(__ubuf__ uint8_t* dst, const __ubuf__ uint8_t* src, int n) {
        ascend_pqc::MlKemCopyWordsVF((__ubuf__ uint32_t*) dst, (__ubuf__ uint32_t*) src, n / 4);
        AscendC::PipeBarrier<PIPE_ALL>();
        for (int i = n & ~3; i < n; ++i)
            dst[i] = src[i];
    }
    __aicore__ inline void prepare(int bytes) {
        (void) bytes;
        AscendC::Duplicate(hashInput.ReinterpretCast<uint32_t>(), 0U, 512);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    __aicore__ inline void
    hashPrepared(int len, __ubuf__ uint8_t* out, int n, int rate, int suffix) {
        const int64_t begin = profile ? AscendC::GetSystemCycle() : 0;
        const int padded = (len / rate + 1) * rate;
        hashInput.SetValue(len, uint8_t(suffix));
        hashInput.SetValue(padded - 1, uint8_t(hashInput.GetValue(padded - 1) ^ 128));
        AscendC::PipeBarrier<PIPE_ALL>();
        ascend_pqc::KeccakSingleHash((__ubuf__ uint32_t*) hashInput.GetPhyAddr(),
                                     (__ubuf__ uint32_t*) table.GetPhyAddr(),
                                     (__ubuf__ uint32_t*) out,
                                     padded / 4,
                                     n / 4,
                                     rate / 4);
        AscendC::PipeBarrier<PIPE_ALL>();
        if (profile) {
            counters[2] += int32_t(AscendC::GetSystemCycle() - begin);
            counters[5] += padded / rate + (n + rate - 1) / rate - 1;
        }
    }
    __aicore__ inline bool tryHash(
        __ubuf__ uint8_t* out, int n, const __ubuf__ uint8_t* in, int len, int rate, int suffix) {
#if PQC_MLKEM_KEYGEN_HASH_PIPELINE
        if (deferPkHash && n == 32 && len == 384 * matrixK + 32 && rate == 136 && suffix == 6) {
            const uint32_t offset = (reinterpret_cast<uintptr_t>(out) -
                                     reinterpret_cast<uintptr_t>(workspace.GetPhyAddr())) /
                                    4;
            AscendC::Duplicate(workspace[offset], 0, 8);
            AscendC::PipeBarrier<PIPE_ALL>();
            return true;
        }
#endif
        if (cachedPkHash && n == 32 && len == 384 * matrixK + 32 && rate == 136 && suffix == 6) {
            readHash(out, cachedPkHash);
            return true;
        }
        if (!fusedHash || len > 1800 ||
            ((reinterpret_cast<uintptr_t>(in) | reinterpret_cast<uintptr_t>(out) | n) & 3))
            return false;
        prepare(len);
        copyWords((__ubuf__ uint8_t*) hashInput.GetPhyAddr(), in, len);
        hashPrepared(len, out, n, rate, suffix);
        return true;
    }
    __aicore__ inline bool tryHash2(__ubuf__ uint8_t* out,
                                    int n,
                                    const __ubuf__ uint8_t* a,
                                    int na,
                                    const __ubuf__ uint8_t* b,
                                    int nb,
                                    int rate,
                                    int suffix) {
#if PQC_MLKEM_KEYGEN_HASH_PIPELINE
        if (cachedKeygenRho && cachedKeygenSigma && n == 64 && na == 32 && nb == 1 && rate == 72 &&
            suffix == 6) {
            readHash(out, cachedKeygenRho);
            readHash(out + 32, cachedKeygenSigma);
            return true;
        }
#endif
        if (cachedFallback && n == 32 && na == 32 && rate == 136 && suffix == 31) {
            readHash(out, cachedFallback);
            return true;
        }
        if (!fusedHash || na + nb > 1800 ||
            ((reinterpret_cast<uintptr_t>(a) | reinterpret_cast<uintptr_t>(b) |
              reinterpret_cast<uintptr_t>(out) | na | n) &
             3))
            return false;
        prepare(na + nb);
        auto* input = (__ubuf__ uint8_t*) hashInput.GetPhyAddr();
        copyWords(input, a, na);
        copyWords(input + na, b, nb);
        hashPrepared(na + nb, out, n, rate, suffix);
        return true;
    }
    __aicore__ inline void copyBytes(__ubuf__ uint8_t* out, const __ubuf__ uint8_t* in, int n) {
        if (vectorCodec)
            copyWords(out, in, n);
        else
            ScalarOperators::copyBytes(out, in, n);
    }
    __aicore__ inline uint32_t
    different(const __ubuf__ uint8_t* a, const __ubuf__ uint8_t* b, int n) {
        if (!vectorCodec)
            return ScalarOperators::different(a, b, n);
        ascend_pqc::MlKemDifferentVF((__ubuf__ uint32_t*) a,
                                     (__ubuf__ uint32_t*) b,
                                     (__ubuf__ uint32_t*) data.GetPhyAddr(),
                                     n / 4);
        AscendC::PipeBarrier<PIPE_ALL>();
        return uint32_t(data.GetValue(0));
    }
    __aicore__ inline bool
    tryNoise(__ubuf__ int32_t* a, const __ubuf__ uint8_t* seed, int nonce, int eta) {
        if (noise) {
            AscendC::GlobalTensor<int32_t> cached;
            cached.SetGlobalBuffer((__gm__ int32_t*) noise + nonce * 256, 256);
            const uint32_t offset = (reinterpret_cast<uintptr_t>(a) -
                                     reinterpret_cast<uintptr_t>(workspace.GetPhyAddr())) /
                                    4;
            AscendC::DataCopy(workspace[offset], cached, 256);
            AscendC::PipeBarrier<PIPE_ALL>();
            return true;
        }
        if (!vectorSample)
            return false;
        prepare(33);
        copyWords((__ubuf__ uint8_t*) hashInput.GetPhyAddr(), seed, 32);
        hashInput.SetValue(32, uint8_t(nonce));
        hashPrepared(33, (__ubuf__ uint8_t*) hashOutput.GetPhyAddr(), 64 * eta, 136, 31);
        ascend_pqc::MlKemCbdVF(a, (__ubuf__ uint32_t*) hashOutput.GetPhyAddr(), eta);
        AscendC::PipeBarrier<PIPE_ALL>();
        return true;
    }
    __aicore__ inline bool
    trySample(__ubuf__ int32_t* a, const __ubuf__ uint8_t* seed, int x, int y) {
        if (matrix) {
            AscendC::GlobalTensor<int32_t> cached;
            cached.SetGlobalBuffer((__gm__ int32_t*) matrix + (x * matrixK + y) * 256, 256);
            const uint32_t offset = (reinterpret_cast<uintptr_t>(a) -
                                     reinterpret_cast<uintptr_t>(workspace.GetPhyAddr())) /
                                    4;
            AscendC::DataCopy(workspace[offset], cached, 256);
            AscendC::PipeBarrier<PIPE_ALL>();
            return true;
        }
        if (!vectorSample)
            return false;
        prepare(34);
        copyWords((__ubuf__ uint8_t*) hashInput.GetPhyAddr(), seed, 32);
        hashInput.SetValue(32, uint8_t(x));
        hashInput.SetValue(33, uint8_t(y));
        hashPrepared(34, (__ubuf__ uint8_t*) hashOutput.GetPhyAddr(), 672, 168, 31);
        ascend_pqc::MlKemRejectVF(a,
                                  (__ubuf__ uint32_t*) hashOutput.GetPhyAddr(),
                                  (__ubuf__ uint32_t*) data.GetPhyAddr());
        AscendC::PipeBarrier<PIPE_ALL>();
        return uint32_t(data.GetValue(0)) >= 256;
    }
    __aicore__ inline bool needsScalarBaseRoots() const {
        return !vectorBase;
    }
    __aicore__ inline void
    pack(__ubuf__ uint8_t* out, const __ubuf__ int32_t* a, int bits, bool compressed) {
        if (!vectorCodec) {
            ScalarOperators::pack(out, a, bits, compressed);
            return;
        }
        ascend_pqc::MlKemQuantizeVF(
            (__ubuf__ int32_t*) data.GetPhyAddr(), (__ubuf__ int32_t*) a, bits, compressed);
        AscendC::PipeBarrier<PIPE_V>();
        ascend_pqc::MlKemPackVF(
            (__ubuf__ uint32_t*) out, (__ubuf__ uint32_t*) data.GetPhyAddr(), bits);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    __aicore__ inline int
    unpack(__ubuf__ int32_t* a, const __ubuf__ uint8_t* in, int bits, bool compressed) {
        if (!vectorCodec)
            return ScalarOperators::unpack(a, in, bits, compressed);
        ascend_pqc::MlKemUnpackVF(
            a, (__ubuf__ uint32_t*) in, (__ubuf__ int32_t*) data.GetPhyAddr(), bits, compressed);
        AscendC::PipeBarrier<PIPE_ALL>();
        return data.GetValue(0) != 0;
    }
    __aicore__ inline void clearPoly(__ubuf__ int32_t* a) {
        if (!vectorCodec) {
            ScalarOperators::clearPoly(a);
            return;
        }
        const uint32_t offset =
            (reinterpret_cast<uintptr_t>(a) - reinterpret_cast<uintptr_t>(workspace.GetPhyAddr())) /
            4;
        AscendC::Duplicate(workspace[offset], 0, 256);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    __aicore__ inline void
    addPoly(__ubuf__ int32_t* a, const __ubuf__ int32_t* b, bool subtract = false) {
        if (!vectorCodec) {
            ScalarOperators::addPoly(a, b, subtract);
            return;
        }
        ascend_pqc::MlKemAddVF(a,
                               (__ubuf__ int32_t*) b,
                               (__ubuf__ uint32_t*) hashInput.GetPhyAddr(),
                               subtract ? 1 : 0);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    __aicore__ inline void
    addMessage(__ubuf__ int32_t* a, const __ubuf__ int32_t* b, const __ubuf__ uint8_t* m) {
        if (!vectorCodec) {
            ScalarOperators::addMessage(a, b, m);
            return;
        }
        ascend_pqc::MlKemAddVF(a, (__ubuf__ int32_t*) b, (__ubuf__ uint32_t*) m, 2);
        AscendC::PipeBarrier<PIPE_ALL>();
    }
    __aicore__ inline void multiply(__ubuf__ int32_t* acc,
                                    const __ubuf__ int32_t* a,
                                    const __ubuf__ int32_t* b,
                                    const __ubuf__ int32_t* roots) {
        if (!naturalBase || !vectorBase) {
            DeviceOperators::multiply(acc, a, b, roots);
            return;
        }
#if PQC_MLKEM_DYNAMIC_BASE
        if (baseReduction == 1)
            ascend_pqc::MlKemBaseMulNaturalVF<1>(acc,
                                                 (__ubuf__ int32_t*) a,
                                                 (__ubuf__ int32_t*) b,
                                                 (__ubuf__ int32_t*) baseTables[512].GetPhyAddr());
        else if (baseReduction == 2)
            ascend_pqc::MlKemBaseMulNaturalVF<2>(acc,
                                                 (__ubuf__ int32_t*) a,
                                                 (__ubuf__ int32_t*) b,
                                                 (__ubuf__ int32_t*) baseTables[512].GetPhyAddr());
        else
            ascend_pqc::MlKemBaseMulNaturalVF<0>(acc,
                                                 (__ubuf__ int32_t*) a,
                                                 (__ubuf__ int32_t*) b,
                                                 (__ubuf__ int32_t*) baseTables[512].GetPhyAddr());
#else
        ascend_pqc::MlKemBaseMulNaturalVF<>(acc,
                                            (__ubuf__ int32_t*) a,
                                            (__ubuf__ int32_t*) b,
                                            (__ubuf__ int32_t*) baseTables[512].GetPhyAddr());
#endif
        AscendC::PipeBarrier<PIPE_ALL>();
    }
};
