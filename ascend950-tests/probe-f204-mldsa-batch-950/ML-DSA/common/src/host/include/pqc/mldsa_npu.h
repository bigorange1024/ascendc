/**
 * ML-DSA NPU 批处理 Host C API。
 *
 * 核心：pqc_mldsa_npu_execute_batch(level, op, items, count)
 *       — 一次调用处理 count 个独立 Sign 或 Verify。
 * 旁路：pqc_mldsa_npu_batch_metrics → device_us / physical AIV（非 PERF KPI）。
 * KPI：benchmark 对 execute_batch 的 Host 墙钟 → mean_host_api_us / ops_s。
 */
#ifndef ASCEND_PQC_MLDSA_NPU_H
#define ASCEND_PQC_MLDSA_NPU_H

#include "pqc/full.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint64_t ntt_launches;
    uint64_t intt_launches;
    uint64_t pointwise_launches;
    uint64_t pointwise_acc_launches;
    uint64_t fused_launches;
    uint64_t polynomials;
    uint64_t padded_polynomials;
    uint64_t batches;
    uint64_t full_batches;
    uint64_t maximum_batch;
    uint64_t reject_launches;
    uint64_t reject_candidates;
    uint64_t reject_s2;
    uint64_t reject_z;
    uint64_t reject_t0;
    uint64_t keygen_launches;
    uint64_t keygen_shake_streams;
} pqc_mldsa_npu_statistics_t;

int pqc_mldsa_npu_initialize(void);
void pqc_mldsa_npu_finalize(void);
/* Number of independent polynomials in one full-device kernel launch.
 * Applications may submit more concurrent requests; the backend emits
 * multiple full waves and a zero-padded tail wave. */
int pqc_mldsa_npu_capacity(void);
int pqc_mldsa_npu_statistics(pqc_mldsa_npu_statistics_t* statistics);
const char* pqc_mldsa_npu_last_error(void);

typedef enum {
    PQC_MLDSA_BATCH_SIGN = 0,
    PQC_MLDSA_BATCH_VERIFY = 1
} pqc_mldsa_batch_operation_t;
typedef struct {
    uint8_t* signature;
    size_t signature_size;
    const uint8_t* message;
    size_t message_size;
    const uint8_t* context;
    size_t context_size;
    const uint8_t* key; /* secret key for Sign; public key for Verify */
    size_t key_size;
    const uint8_t* randomness; /* 32 bytes for Sign; unused for Verify */
    size_t randomness_size;
    int status;
    int attempts;
} pqc_mldsa_npu_batch_item_t;
/* Complete Sign/Verify, 44/65/87. One independent request per logical AIV
 * block; each request includes matrix expansion and all rejection attempts.
 * Count 1..16384; message/context lengths must be uniform within a batch.
 * Inputs may be NULL only when their required length is zero. An invalid
 * signature returns PQC_ERROR_VERIFY in that item without aborting the batch. */
int pqc_mldsa_npu_execute_batch(pqc_mldsa_parameter_t parameter,
                                pqc_mldsa_batch_operation_t operation,
                                pqc_mldsa_npu_batch_item_t* items,
                                size_t count);
int pqc_mldsa_npu_batch_metrics(double* device_us, int* physical_aivs);

int pqc_mldsa_npu_sizes(pqc_mldsa_parameter_t parameter, pqc_mldsa_sizes_t* sizes);
int pqc_mldsa_npu_keypair(pqc_mldsa_parameter_t parameter,
                          uint8_t* public_key,
                          size_t public_key_size,
                          uint8_t* secret_key,
                          size_t secret_key_size);
int pqc_mldsa_npu_keypair_from_seed(pqc_mldsa_parameter_t parameter,
                                    uint8_t* public_key,
                                    size_t public_key_size,
                                    uint8_t* secret_key,
                                    size_t secret_key_size,
                                    const uint8_t* seed,
                                    size_t seed_size);
/* Throughput path: tight arrays with parameter-dependent pk/sk strides and a
 * fixed 32-byte seed stride. PQC_MLDSA_KEYGEN_BATCH_CAPACITY selects the
 * allocation limit (1..4096, default 16). The AIV path uses seven launches.
 * PQC_MLDSA_BATCH_SHAKE_STATES / PQC_MLDSA_BATCH_HASH_STATES override widths
 * only for this batch API, keeping single-request KeyGen settings intact.
 * PQC_MLDSA_KEYGEN_CUBE=1 selects the experimental ML-DSA-44/65/87 path with
 * both NTT directions on Cube and four device layout adapters (11 launches).
 * ML-DSA-87 H(pk) requires PQC_MLDSA_KEYGEN_HASH_STATES<=32; its width-64
 * public-key cache exceeds the kernel's UB capacity. */
int pqc_mldsa_npu_keypair_batch_from_seed(pqc_mldsa_parameter_t parameter,
                                          uint8_t* public_keys,
                                          size_t public_keys_size,
                                          uint8_t* secret_keys,
                                          size_t secret_keys_size,
                                          const uint8_t* seeds,
                                          size_t seeds_size,
                                          size_t batch);
int pqc_mldsa_npu_sign(pqc_mldsa_parameter_t parameter,
                       uint8_t* signature,
                       size_t signature_size,
                       const uint8_t* message,
                       size_t message_size,
                       const uint8_t* context,
                       size_t context_size,
                       const uint8_t* secret_key,
                       size_t secret_key_size);
int pqc_mldsa_npu_sign_with_randomness(pqc_mldsa_parameter_t parameter,
                                       uint8_t* signature,
                                       size_t signature_size,
                                       const uint8_t* message,
                                       size_t message_size,
                                       const uint8_t* context,
                                       size_t context_size,
                                       const uint8_t* randomness,
                                       size_t randomness_size,
                                       const uint8_t* secret_key,
                                       size_t secret_key_size);
int pqc_mldsa_npu_verify(pqc_mldsa_parameter_t parameter,
                         const uint8_t* signature,
                         size_t signature_size,
                         const uint8_t* message,
                         size_t message_size,
                         const uint8_t* context,
                         size_t context_size,
                         const uint8_t* public_key,
                         size_t public_key_size);

/* ML-DSA-44 specialized throughput experiment: process one independent request
 * per AIV. The ordinary single-request Sign/Verify API supports 44/65/87.
 * Inputs use fixed strides and a common message/context length.  The caller
 * receives the raw device Verify status for every request (zero is valid).
 * The current kernel accepts 1..16 requests per wave. */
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

#ifdef __cplusplus
}
#endif

#endif
