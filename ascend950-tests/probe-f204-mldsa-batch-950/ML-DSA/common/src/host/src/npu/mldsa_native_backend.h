/**
 * ML-DSA 批处理设备/Host 组件（950）。
 * 隶属跨请求 batch 吞吐路线；勿与 910 aiv-ntt-shard 混读。
 */
#ifndef ASCEND_PQC_MLDSA_NATIVE_BACKEND_H
#define ASCEND_PQC_MLDSA_NATIVE_BACKEND_H

#include <stdlib.h>
#include "mldsa_backend_runtime.h"

#define MLD_NATIVE_FUNC_SUCCESS 0
#define MLD_NATIVE_FUNC_FALLBACK -1
#define MLD_USE_NATIVE_NTT
#define MLD_USE_NATIVE_INTT
#define MLD_USE_NATIVE_POLYVECL_NTT
#define MLD_USE_NATIVE_POLYVECK_NTT
#define MLD_USE_NATIVE_POLYVECK_INTT
#define MLD_USE_NATIVE_POINTWISE_MONTGOMERY
#define MLD_USE_NATIVE_POINTWISE_INTT
#define MLD_USE_NATIVE_POLYVECL_POINTWISE_ACC_MONTGOMERY_L4
#define MLD_USE_NATIVE_POLYVECL_POINTWISE_ACC_MONTGOMERY_L5
#define MLD_USE_NATIVE_POLYVECL_POINTWISE_ACC_MONTGOMERY_L7
#define MLD_USE_NATIVE_POLYVECL_POINTWISE_ACC_INTT_L4
#define MLD_USE_NATIVE_POLYVECL_POINTWISE_ACC_INTT_L5
#define MLD_USE_NATIVE_POLYVECL_POINTWISE_ACC_INTT_L7
#define MLD_USE_NATIVE_VERIFY_ROW_L4
#define MLD_USE_NATIVE_REJECT

#if defined(MLD_CONFIG_REDUCE_RAM)
#error The fused Ascend ML-DSA reject backend requires eager coefficient vectors
#endif

/* The custom backend is complete for the enabled primitives. */
#undef MLD_SYS_X86_64
#undef MLD_SYS_AARCH64
#undef MLD_SYS_ARMV81M_MVE

static MLD_INLINE int mld_npu_require_success(int status) {
    if (status != 0)
        abort();
    return MLD_NATIVE_FUNC_SUCCESS;
}

static MLD_INLINE int mld_ntt_native(int32_t coefficients[256]) {
    return mld_npu_require_success(pqc_mldsa_npu_transform(coefficients, 0));
}

static MLD_INLINE int mld_intt_native(int32_t coefficients[256]) {
    return mld_npu_require_success(pqc_mldsa_npu_transform(coefficients, 1));
}

static MLD_INLINE int mld_polyvec_ntt_native(int32_t* coefficients, int polynomial_count) {
    return mld_npu_require_success(
        pqc_mldsa_npu_transform_batch(coefficients, polynomial_count, 0));
}

static MLD_INLINE int mld_polyvec_intt_native(int32_t* coefficients, int polynomial_count) {
    return mld_npu_require_success(
        pqc_mldsa_npu_transform_batch(coefficients, polynomial_count, 1));
}

static MLD_INLINE int mld_poly_pointwise_montgomery_native(int32_t lhs[256],
                                                           const int32_t rhs[256]) {
    return mld_npu_require_success(pqc_mldsa_npu_pointwise(lhs, rhs));
}

static MLD_INLINE int mld_poly_pointwise_intt_native(int32_t lhs[256], const int32_t rhs[256]) {
    return mld_npu_require_success(pqc_mldsa_npu_pointwise_intt(lhs, rhs));
}

static MLD_INLINE int mld_polyvecl_pointwise_acc_montgomery_l4_native(int32_t result[256],
                                                                      const int32_t lhs[4][256],
                                                                      const int32_t rhs[4][256]) {
    return mld_npu_require_success(pqc_mldsa_npu_pointwise_acc(result, &lhs[0][0], &rhs[0][0], 4));
}

static MLD_INLINE int mld_polyvecl_pointwise_acc_montgomery_l5_native(int32_t result[256],
                                                                      const int32_t lhs[5][256],
                                                                      const int32_t rhs[5][256]) {
    return mld_npu_require_success(pqc_mldsa_npu_pointwise_acc(result, &lhs[0][0], &rhs[0][0], 5));
}

static MLD_INLINE int mld_polyvecl_pointwise_acc_montgomery_l7_native(int32_t result[256],
                                                                      const int32_t lhs[7][256],
                                                                      const int32_t rhs[7][256]) {
    return mld_npu_require_success(pqc_mldsa_npu_pointwise_acc(result, &lhs[0][0], &rhs[0][0], 7));
}

static MLD_INLINE int mld_polyvecl_pointwise_acc_intt_l4_native(int32_t result[256],
                                                                const int32_t lhs[4][256],
                                                                const int32_t rhs[4][256]) {
    return mld_npu_require_success(
        pqc_mldsa_npu_pointwise_acc_intt(result, &lhs[0][0], &rhs[0][0], 4));
}

static MLD_INLINE int mld_polyvecl_pointwise_acc_intt_l5_native(int32_t result[256],
                                                                const int32_t lhs[5][256],
                                                                const int32_t rhs[5][256]) {
    return mld_npu_require_success(
        pqc_mldsa_npu_pointwise_acc_intt(result, &lhs[0][0], &rhs[0][0], 5));
}

static MLD_INLINE int mld_polyvecl_pointwise_acc_intt_l7_native(int32_t result[256],
                                                                const int32_t lhs[7][256],
                                                                const int32_t rhs[7][256]) {
    return mld_npu_require_success(
        pqc_mldsa_npu_pointwise_acc_intt(result, &lhs[0][0], &rhs[0][0], 7));
}

static MLD_INLINE int mld_verify_row_l4_native(int32_t result[256],
                                               const int32_t matrix_row[4][256],
                                               const int32_t z_hat[4][256],
                                               const int32_t shifted_t1_hat[256],
                                               const int32_t challenge_hat[256]) {
    return mld_npu_require_success(pqc_mldsa_npu_verify_row_l4(
        result, &matrix_row[0][0], &z_hat[0][0], shifted_t1_hat, challenge_hat));
}

static MLD_INLINE int mld_reject_native(int32_t* z,
                                        int32_t* w0,
                                        const int32_t challenge[256],
                                        const int32_t* s1,
                                        const int32_t* s2,
                                        const int32_t* t0,
                                        const int32_t* y,
                                        int* reject_stage) {
    return mld_npu_require_success(pqc_mldsa_npu_reject(z,
                                                        w0,
                                                        challenge,
                                                        s1,
                                                        s2,
                                                        t0,
                                                        y,
                                                        MLDSA_K,
                                                        MLDSA_L,
                                                        MLDSA_TAU,
                                                        MLDSA_GAMMA1,
                                                        MLDSA_GAMMA2,
                                                        MLDSA_BETA,
                                                        reject_stage));
}

#endif
