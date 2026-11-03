/**
 * ML-DSA 批处理设备/Host 组件（950）。
 * 隶属跨请求 batch 吞吐路线；勿与 910 aiv-ntt-shard 混读。
 */
#include "adapters.h"
#include "mldsa_native.h"

#include <stdlib.h>

#if defined(PQC_MLDSA_NPU_BACKEND)
#include "mldsa_backend_runtime.h"
#endif

#if defined(PQC_MLDSA_NPU_BACKEND)
static int pqc_mldsa_use_device_keygen(void) {
    const char* value = getenv("PQC_MLDSA_DEVICE_KEYGEN");
    return value != NULL && value[0] == '1' && value[1] == '\0';
}

static int pqc_mldsa_use_device_flow(void) {
    const char* value = getenv("PQC_MLDSA_DEVICE_FLOW");
    return value != NULL && value[0] == '1' && value[1] == '\0';
}
#endif

#if defined(PQC_MLDSA_NPU_BACKEND) && PQC_MLDSA_LEVEL == 44
#define PQC_MLDSA_FN(name) pqc_internal_npu_mldsa44_##name
#define PQC_MLDSA_UPSTREAM(name) PQC_ASCEND_NPU_MLDSA44_##name
#elif defined(PQC_MLDSA_NPU_BACKEND) && PQC_MLDSA_LEVEL == 65
#define PQC_MLDSA_FN(name) pqc_internal_npu_mldsa65_##name
#define PQC_MLDSA_UPSTREAM(name) PQC_ASCEND_NPU_MLDSA65_##name
#elif defined(PQC_MLDSA_NPU_BACKEND) && PQC_MLDSA_LEVEL == 87
#define PQC_MLDSA_FN(name) pqc_internal_npu_mldsa87_##name
#define PQC_MLDSA_UPSTREAM(name) PQC_ASCEND_NPU_MLDSA87_##name
#elif PQC_MLDSA_LEVEL == 44
#define PQC_MLDSA_FN(name) pqc_internal_mldsa44_##name
#define PQC_MLDSA_UPSTREAM(name) PQCP_MLDSA_NATIVE_MLDSA44_##name
#elif PQC_MLDSA_LEVEL == 65
#define PQC_MLDSA_FN(name) pqc_internal_mldsa65_##name
#define PQC_MLDSA_UPSTREAM(name) PQCP_MLDSA_NATIVE_MLDSA65_##name
#elif PQC_MLDSA_LEVEL == 87
#define PQC_MLDSA_FN(name) pqc_internal_mldsa87_##name
#define PQC_MLDSA_UPSTREAM(name) PQCP_MLDSA_NATIVE_MLDSA87_##name
#else
#error Unsupported PQC_MLDSA_LEVEL
#endif

int PQC_MLDSA_FN(keypair)(uint8_t* pk, uint8_t* sk) {
#if defined(PQC_MLDSA_NPU_BACKEND)
    uint8_t seed[32];
    int status;
    if (pqc_internal_randombytes(seed, sizeof(seed)) != 0)
        return -1;
    if (pqc_mldsa_use_device_keygen())
        status = pqc_mldsa_npu_keygen_from_seed(pk, sk, seed, PQC_MLDSA_LEVEL);
    else
        status = PQC_MLDSA_UPSTREAM(keypair_internal)(pk, sk, seed);
    for (size_t i = 0; i < sizeof(seed); ++i)
        seed[i] = 0;
    return status;
#else
    return PQC_MLDSA_UPSTREAM(keypair)(pk, sk);
#endif
}

int PQC_MLDSA_FN(keypair_from_seed)(uint8_t* pk, uint8_t* sk, const uint8_t* seed) {
#if defined(PQC_MLDSA_NPU_BACKEND)
    if (pqc_mldsa_use_device_keygen())
        return pqc_mldsa_npu_keygen_from_seed(pk, sk, seed, PQC_MLDSA_LEVEL);
    return PQC_MLDSA_UPSTREAM(keypair_internal)(pk, sk, seed);
#else
    return PQC_MLDSA_UPSTREAM(keypair_internal)(pk, sk, seed);
#endif
}

int PQC_MLDSA_FN(sign)(uint8_t* sig,
                       const uint8_t* message,
                       size_t message_size,
                       const uint8_t* context,
                       size_t context_size,
                       const uint8_t* sk) {
#if defined(PQC_MLDSA_NPU_BACKEND)
    if (pqc_mldsa_use_device_flow()) {
        uint8_t randomness[32];
        int attempts = 0;
        int status;
        size_t i;
        if (pqc_internal_randombytes(randomness, sizeof(randomness)) != 0)
            return -1;
        status = pqc_mldsa_npu_sign_end_to_end(sig,
                                               message,
                                               message_size,
                                               context,
                                               context_size,
                                               randomness,
                                               sk,
                                               PQC_MLDSA_LEVEL,
                                               &attempts);
        for (i = 0; i < sizeof(randomness); ++i)
            randomness[i] = 0;
        return status;
    }
#endif
    return PQC_MLDSA_UPSTREAM(signature)(sig, message, message_size, context, context_size, sk);
}

int PQC_MLDSA_FN(sign_with_randomness)(uint8_t* sig,
                                       const uint8_t* message,
                                       size_t message_size,
                                       const uint8_t* context,
                                       size_t context_size,
                                       const uint8_t* randomness,
                                       const uint8_t* sk) {
#if defined(PQC_MLDSA_NPU_BACKEND)
    if (pqc_mldsa_use_device_flow()) {
        int attempts = 0;
        return pqc_mldsa_npu_sign_end_to_end(sig,
                                             message,
                                             message_size,
                                             context,
                                             context_size,
                                             randomness,
                                             sk,
                                             PQC_MLDSA_LEVEL,
                                             &attempts);
    }
#endif
    uint8_t prefix[257];
    size_t i;
    if (context_size > 255) {
        return -1;
    }
    prefix[0] = 0;
    prefix[1] = (uint8_t) context_size;
    for (i = 0; i < context_size; ++i) {
        prefix[i + 2] = context[i];
    }
    return PQC_MLDSA_UPSTREAM(signature_internal)(
        sig, message, message_size, prefix, context_size + 2, randomness, sk, 0);
}

int PQC_MLDSA_FN(verify)(const uint8_t* sig,
                         const uint8_t* message,
                         size_t message_size,
                         const uint8_t* context,
                         size_t context_size,
                         const uint8_t* pk) {
#if defined(PQC_MLDSA_NPU_BACKEND)
    if (pqc_mldsa_use_device_flow())
        return pqc_mldsa_npu_verify_end_to_end(
            sig, message, message_size, context, context_size, pk, PQC_MLDSA_LEVEL);
#endif
    return PQC_MLDSA_UPSTREAM(verify)(sig, message, message_size, context, context_size, pk);
}
