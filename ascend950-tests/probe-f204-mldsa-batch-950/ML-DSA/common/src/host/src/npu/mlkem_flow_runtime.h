/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int pqc_mlkem_device_flow_enabled(void);
int pqc_mlkem_flow_initialize(void);
void pqc_mlkem_flow_finalize(void);
const char* pqc_mlkem_flow_last_error(void);
int pqc_mlkem_flow_run(int parameter,
                       int operation,
                       uint8_t* pk,
                       uint8_t* sk,
                       uint8_t* ct,
                       uint8_t* ss,
                       const uint8_t* input_key,
                       const uint8_t* input_ct,
                       const uint8_t* coins);
#ifdef __cplusplus
}
#endif
