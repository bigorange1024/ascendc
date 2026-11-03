/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#ifndef ASCEND_PQC_MLKEM_NPU_H
#define ASCEND_PQC_MLKEM_NPU_H

#include "pqc/full.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint64_t ntt_launches;
    uint64_t intt_launches;
    uint64_t basemul_launches;
} pqc_mlkem_npu_statistics_t;

int pqc_mlkem_npu_initialize(void);
void pqc_mlkem_npu_finalize(void);
int pqc_mlkem_npu_set_thread_slot(int slot);
int pqc_mlkem_npu_statistics(pqc_mlkem_npu_statistics_t* statistics);
const char* pqc_mlkem_npu_last_error(void);

typedef enum {
    PQC_MLKEM_BATCH_KEYGEN = 0,
    PQC_MLKEM_BATCH_ENCAPS = 1,
    PQC_MLKEM_BATCH_DECAPS = 2
} pqc_mlkem_batch_operation_t;

/* Independent complete-device requests, 1..65536 items per launch. Buffers
 * have the sizes reported by pqc_mlkem_npu_sizes. KeyGen writes pk/sk and
 * consumes 64 coin bytes; Encaps reads pk, consumes 32 coin bytes and writes
 * ct/ss; Decaps reads sk/ct and writes ss. Unused fields may be NULL/zero.
 * Each item's status is PQC_SUCCESS or PQC_ERROR_CRYPTO. A rejected item does
 * not prevent the other items from completing. No CPU crypto fallback. */
typedef struct {
    uint8_t* public_key;
    size_t public_key_size;
    uint8_t* secret_key;
    size_t secret_key_size;
    uint8_t* ciphertext;
    size_t ciphertext_size;
    uint8_t* shared_secret;
    size_t shared_secret_size;
    const uint8_t* coins;
    size_t coins_size;
    int status;
} pqc_mlkem_npu_batch_item_t;

int pqc_mlkem_npu_execute_batch(pqc_mlkem_parameter_t parameter,
                                pqc_mlkem_batch_operation_t operation,
                                pqc_mlkem_npu_batch_item_t* items,
                                size_t count);
/* Last serialized batch: event interval around the complete kernel launch,
 * including UB setup and erasure, excluding Host packing and transfers. */
int pqc_mlkem_npu_batch_metrics(double* device_us, int* blocks);

int pqc_mlkem_npu_sizes(pqc_mlkem_parameter_t parameter, pqc_mlkem_sizes_t* sizes);
int pqc_mlkem_npu_keypair_derand(pqc_mlkem_parameter_t parameter,
                                 uint8_t* public_key,
                                 size_t public_key_size,
                                 uint8_t* secret_key,
                                 size_t secret_key_size,
                                 const uint8_t* coins,
                                 size_t coins_size);
int pqc_mlkem_npu_encaps_derand(pqc_mlkem_parameter_t parameter,
                                uint8_t* ciphertext,
                                size_t ciphertext_size,
                                uint8_t* shared_secret,
                                size_t shared_secret_size,
                                const uint8_t* public_key,
                                size_t public_key_size,
                                const uint8_t* coins,
                                size_t coins_size);
int pqc_mlkem_npu_decaps(pqc_mlkem_parameter_t parameter,
                         uint8_t* shared_secret,
                         size_t shared_secret_size,
                         const uint8_t* ciphertext,
                         size_t ciphertext_size,
                         const uint8_t* secret_key,
                         size_t secret_key_size);

#ifdef __cplusplus
}
#endif

#endif
