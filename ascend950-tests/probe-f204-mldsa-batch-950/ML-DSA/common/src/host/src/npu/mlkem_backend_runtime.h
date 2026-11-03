/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#ifndef ASCEND_PQC_MLKEM_BACKEND_RUNTIME_H
#define ASCEND_PQC_MLKEM_BACKEND_RUNTIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int pqc_mlkem_npu_backend_initialize(void);
void pqc_mlkem_npu_backend_finalize(void);
int pqc_mlkem_npu_backend_set_thread_slot(int slot);
int pqc_mlkem_npu_transform(int16_t coefficients[256], int inverse);
int pqc_mlkem_npu_basemul_acc(int16_t result[256],
                              const int16_t* lhs,
                              const int16_t* rhs,
                              int vector_length);
int pqc_mlkem_npu_backend_statistics(uint64_t* ntt_launches,
                                     uint64_t* intt_launches,
                                     uint64_t* basemul_launches);
const char* pqc_mlkem_npu_backend_last_error(void);

#ifdef __cplusplus
}
#endif

#endif
