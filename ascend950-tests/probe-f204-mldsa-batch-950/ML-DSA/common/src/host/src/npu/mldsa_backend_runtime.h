/**
 * ML-DSA 批处理设备/Host 组件（950）。
 * 隶属跨请求 batch 吞吐路线；勿与 910 aiv-ntt-shard 混读。
 */
#ifndef ASCEND_PQC_MLDSA_BACKEND_RUNTIME_H
#define ASCEND_PQC_MLDSA_BACKEND_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int pqc_mldsa_npu_backend_initialize(void);
void pqc_mldsa_npu_backend_finalize(void);
int pqc_mldsa_npu_keygen_from_seed(uint8_t* public_key,
                                   uint8_t* secret_key,
                                   const uint8_t seed[32],
                                   int parameter_set);
int pqc_mldsa_npu_keygen_batch_from_seed(uint8_t* public_keys,
                                         uint8_t* secret_keys,
                                         const uint8_t* seeds,
                                         size_t batch,
                                         int parameter_set);
int pqc_mldsa_npu_sign_end_to_end(uint8_t* signature,
                                  const uint8_t* message,
                                  size_t message_size,
                                  const uint8_t* context,
                                  size_t context_size,
                                  const uint8_t randomness[32],
                                  const uint8_t* secret_key,
                                  int parameter_set,
                                  int* attempts);
int pqc_mldsa_npu_verify_end_to_end(const uint8_t* signature,
                                    const uint8_t* message,
                                    size_t message_size,
                                    const uint8_t* context,
                                    size_t context_size,
                                    const uint8_t* public_key,
                                    int parameter_set);
int pqc_mldsa_npu_verify_batch44(const uint8_t* signatures,
                                 size_t signature_stride,
                                 const uint8_t* messages,
                                 size_t message_stride,
                                 size_t message_size,
                                 const uint8_t* contexts,
                                 size_t context_stride,
                                 size_t context_size,
                                 const uint8_t* public_keys,
                                 size_t public_key_stride,
                                 int32_t* verify_statuses,
                                 size_t batch);
int pqc_mldsa_npu_keygen_debug_workspace(int32_t* workspace,
                                         size_t workspace_elements,
                                         const uint8_t seed[32],
                                         int parameter_set);
int pqc_mldsa_npu_keygen_debug_batch_workspace(int32_t* workspace,
                                               size_t workspace_elements,
                                               const uint8_t* seeds,
                                               size_t batch,
                                               int parameter_set);
int pqc_mldsa_npu_keygen_debug_outputs(uint8_t* public_key,
                                       uint8_t* secret_key,
                                       int32_t* workspace,
                                       size_t workspace_elements,
                                       const uint8_t seed[32],
                                       int parameter_set,
                                       int start_stage);
int pqc_mldsa_npu_transform(int32_t coefficients[256], int inverse);
int pqc_mldsa_npu_transform_batch(int32_t* coefficients, int polynomial_count, int inverse);
int pqc_mldsa_npu_pointwise(int32_t lhs[256], const int32_t rhs[256]);
int pqc_mldsa_npu_pointwise_intt(int32_t lhs[256], const int32_t rhs[256]);
int pqc_mldsa_npu_pointwise_acc(int32_t result[256],
                                const int32_t* lhs,
                                const int32_t* rhs,
                                int vector_length);
int pqc_mldsa_npu_pointwise_acc_intt(int32_t result[256],
                                     const int32_t* lhs,
                                     const int32_t* rhs,
                                     int vector_length);
/* Diagnostic/batched primitive used to validate multi-row AIV layout before
 * enabling whole-matrix fusion in the FIPS control flow. */
int pqc_mldsa_npu_matrix_pointwise_acc_intt(int32_t* results,
                                            const int32_t* matrix,
                                            const int32_t* vector,
                                            int row_count,
                                            int vector_length);
/* ML-DSA-44 Verify row, in the NTT domain:
 * sum_j matrix[j]*z[j] - shifted_t1_hat*challenge_hat. */
int pqc_mldsa_npu_verify_row_l4(int32_t result[256],
                                const int32_t* matrix_row,
                                const int32_t* z_hat,
                                const int32_t shifted_t1_hat[256],
                                const int32_t challenge_hat[256]);
int pqc_mldsa_npu_reject(int32_t* z,
                         int32_t* w0,
                         const int32_t challenge[256],
                         const int32_t* s1,
                         const int32_t* s2,
                         const int32_t* t0,
                         const int32_t* y,
                         int k,
                         int l,
                         int tau,
                         int gamma1,
                         int gamma2,
                         int beta,
                         int* reject_stage);
int pqc_mldsa_npu_backend_capacity(void);
int pqc_mldsa_npu_backend_statistics(uint64_t* ntt_launches,
                                     uint64_t* intt_launches,
                                     uint64_t* pointwise_launches,
                                     uint64_t* pointwise_acc_launches,
                                     uint64_t* fused_launches,
                                     uint64_t* polynomials,
                                     uint64_t* padded_polynomials,
                                     uint64_t* batches,
                                     uint64_t* full_batches,
                                     uint64_t* maximum_batch,
                                     uint64_t* reject_launches,
                                     uint64_t* reject_candidates,
                                     uint64_t* reject_s2,
                                     uint64_t* reject_z,
                                     uint64_t* reject_t0,
                                     uint64_t* keygen_launches,
                                     uint64_t* keygen_shake_streams);
const char* pqc_mldsa_npu_backend_last_error(void);

#ifdef __cplusplus
}
#endif

#endif
