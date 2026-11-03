/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#include "adapters.h"
#include "mlkem_native.h"

#if defined(PQC_MLKEM_NPU_BACKEND) && PQC_MLKEM_LEVEL == 512
#define PQC_MLKEM_FN(name) pqc_internal_npu_mlkem512_##name
#elif defined(PQC_MLKEM_NPU_BACKEND) && PQC_MLKEM_LEVEL == 768
#define PQC_MLKEM_FN(name) pqc_internal_npu_mlkem768_##name
#elif defined(PQC_MLKEM_NPU_BACKEND) && PQC_MLKEM_LEVEL == 1024
#define PQC_MLKEM_FN(name) pqc_internal_npu_mlkem1024_##name
#elif PQC_MLKEM_LEVEL == 512
#define PQC_MLKEM_FN(name) pqc_internal_mlkem512_##name
#elif PQC_MLKEM_LEVEL == 768
#define PQC_MLKEM_FN(name) pqc_internal_mlkem768_##name
#elif PQC_MLKEM_LEVEL == 1024
#define PQC_MLKEM_FN(name) pqc_internal_mlkem1024_##name
#else
#error Unsupported PQC_MLKEM_LEVEL
#endif

int PQC_MLKEM_FN(keypair)(uint8_t* pk, uint8_t* sk) {
    return crypto_kem_keypair(pk, sk);
}

int PQC_MLKEM_FN(keypair_derand)(uint8_t* pk, uint8_t* sk, const uint8_t* coins) {
    return crypto_kem_keypair_derand(pk, sk, coins);
}

int PQC_MLKEM_FN(encaps)(uint8_t* ct, uint8_t* ss, const uint8_t* pk) {
    return crypto_kem_enc(ct, ss, pk);
}

int PQC_MLKEM_FN(encaps_derand)(uint8_t* ct, uint8_t* ss, const uint8_t* pk, const uint8_t* coins) {
    return crypto_kem_enc_derand(ct, ss, pk, coins);
}

int PQC_MLKEM_FN(decaps)(uint8_t* ss, const uint8_t* ct, const uint8_t* sk) {
    return crypto_kem_dec(ss, ct, sk);
}
