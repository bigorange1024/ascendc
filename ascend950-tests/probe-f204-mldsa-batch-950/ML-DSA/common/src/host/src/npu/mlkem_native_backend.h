/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#ifndef ASCEND_PQC_MLKEM_NATIVE_BACKEND_H
#define ASCEND_PQC_MLKEM_NATIVE_BACKEND_H

#include "mlkem_backend_runtime.h"

#define MLK_NATIVE_FUNC_SUCCESS 0
#define MLK_NATIVE_FUNC_FALLBACK -1
#define MLK_USE_NATIVE_NTT
#define MLK_USE_NATIVE_INTT
#define MLK_USE_NATIVE_POLYVEC_BASEMUL_ACC_MONTGOMERY_CACHED
#define MLK_USE_NATIVE_POLY_MULCACHE_COMPUTE

/*
 * The monolithic upstream source conditionally appends its bundled CPU
 * assembly after including this custom backend.  This project vendors only
 * the portable source and supplies its own NPU backend, so suppress those
 * architecture-specific append blocks.
 */
#undef MLK_SYS_X86_64
#undef MLK_SYS_AARCH64
#undef MLK_SYS_AARCH64_EB
#undef MLK_SYS_RISCV64
#undef MLK_SYS_PPC64LE
#undef MLK_SYS_ARMV81M_MVE

static MLK_INLINE int mlk_ntt_native(int16_t coefficients[256]) {
    return pqc_mlkem_npu_transform(coefficients, 0);
}

static MLK_INLINE int mlk_intt_native(int16_t coefficients[256]) {
    return pqc_mlkem_npu_transform(coefficients, 1);
}

static MLK_INLINE int mlk_poly_mulcache_compute_native(int16_t cache[128],
                                                       const int16_t coefficients[256]) {
    unsigned i;
    (void) coefficients;
    for (i = 0; i < 128; ++i)
        cache[i] = 0;
    return MLK_NATIVE_FUNC_SUCCESS;
}

static MLK_INLINE int mlk_polyvec_basemul_acc_montgomery_cached_k2_native(
    int16_t result[256], const int16_t* lhs, const int16_t* rhs, const int16_t* rhs_cache) {
    (void) rhs_cache;
    return pqc_mlkem_npu_basemul_acc(result, lhs, rhs, 2);
}

static MLK_INLINE int mlk_polyvec_basemul_acc_montgomery_cached_k3_native(
    int16_t result[256], const int16_t* lhs, const int16_t* rhs, const int16_t* rhs_cache) {
    (void) rhs_cache;
    return pqc_mlkem_npu_basemul_acc(result, lhs, rhs, 3);
}

static MLK_INLINE int mlk_polyvec_basemul_acc_montgomery_cached_k4_native(
    int16_t result[256], const int16_t* lhs, const int16_t* rhs, const int16_t* rhs_cache) {
    (void) rhs_cache;
    return pqc_mlkem_npu_basemul_acc(result, lhs, rhs, 4);
}

#endif
