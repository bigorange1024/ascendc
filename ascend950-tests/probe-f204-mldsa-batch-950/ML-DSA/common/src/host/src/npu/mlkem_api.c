/**
 * ML-KEM 批处理设备侧组件（950 AIV/AIC）。
 * 被 encaps/decaps/keygen 主核或 Host runtime 间接使用；详见文件内入口与宏开关。
 */
#include "pqc/mlkem_npu.h"
#include "../portable/adapters.h"
#include "mlkem_backend_runtime.h"
#include "mlkem_flow_runtime.h"

typedef int (*keypair_fn)(uint8_t*, uint8_t*, const uint8_t*);
typedef int (*encaps_fn)(uint8_t*, uint8_t*, const uint8_t*, const uint8_t*);
typedef int (*decaps_fn)(uint8_t*, const uint8_t*, const uint8_t*);

typedef struct {
    pqc_mlkem_sizes_t sizes;
    keypair_fn keypair;
    encaps_fn encaps;
    decaps_fn decaps;
} dispatch_t;

static int dispatch(pqc_mlkem_parameter_t parameter, dispatch_t* d) {
    if (d == NULL)
        return PQC_ERROR_INVALID_ARGUMENT;
    switch (parameter) {
    case PQC_MLKEM_512:
        d->sizes = (pqc_mlkem_sizes_t){800, 1632, 768, 32};
        d->keypair = pqc_internal_npu_mlkem512_keypair_derand;
        d->encaps = pqc_internal_npu_mlkem512_encaps_derand;
        d->decaps = pqc_internal_npu_mlkem512_decaps;
        break;
    case PQC_MLKEM_768:
        d->sizes = (pqc_mlkem_sizes_t){1184, 2400, 1088, 32};
        d->keypair = pqc_internal_npu_mlkem768_keypair_derand;
        d->encaps = pqc_internal_npu_mlkem768_encaps_derand;
        d->decaps = pqc_internal_npu_mlkem768_decaps;
        break;
    case PQC_MLKEM_1024:
        d->sizes = (pqc_mlkem_sizes_t){1568, 3168, 1568, 32};
        d->keypair = pqc_internal_npu_mlkem1024_keypair_derand;
        d->encaps = pqc_internal_npu_mlkem1024_encaps_derand;
        d->decaps = pqc_internal_npu_mlkem1024_decaps;
        break;
    default:
        return PQC_ERROR_INVALID_ARGUMENT;
    }
    return PQC_SUCCESS;
}

static int valid(const void* buffer, size_t supplied, size_t required) {
    return buffer != NULL && supplied >= required;
}

int pqc_mlkem_npu_initialize(void) {
    if (pqc_mlkem_npu_backend_initialize() != 0)
        return PQC_ERROR_CRYPTO;
    if (pqc_mlkem_device_flow_enabled() && pqc_mlkem_flow_initialize() != 0)
        return PQC_ERROR_CRYPTO;
    return PQC_SUCCESS;
}

void pqc_mlkem_npu_finalize(void) {
    pqc_mlkem_flow_finalize();
    pqc_mlkem_npu_backend_finalize();
}

int pqc_mlkem_npu_set_thread_slot(int slot) {
    return pqc_mlkem_npu_backend_set_thread_slot(slot) == 0 ? PQC_SUCCESS
                                                            : PQC_ERROR_INVALID_ARGUMENT;
}

int pqc_mlkem_npu_statistics(pqc_mlkem_npu_statistics_t* statistics) {
    if (statistics == NULL)
        return PQC_ERROR_INVALID_ARGUMENT;
    return pqc_mlkem_npu_backend_statistics(&statistics->ntt_launches,
                                            &statistics->intt_launches,
                                            &statistics->basemul_launches) == 0
               ? PQC_SUCCESS
               : PQC_ERROR_CRYPTO;
}

const char* pqc_mlkem_npu_last_error(void) {
    if (pqc_mlkem_device_flow_enabled() && pqc_mlkem_flow_last_error()[0])
        return pqc_mlkem_flow_last_error();
    return pqc_mlkem_npu_backend_last_error();
}

int pqc_mlkem_npu_sizes(pqc_mlkem_parameter_t parameter, pqc_mlkem_sizes_t* sizes) {
    dispatch_t d;
    if (sizes == NULL || dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    *sizes = d.sizes;
    return PQC_SUCCESS;
}

int pqc_mlkem_npu_keypair_derand(pqc_mlkem_parameter_t parameter,
                                 uint8_t* pk,
                                 size_t pk_size,
                                 uint8_t* sk,
                                 size_t sk_size,
                                 const uint8_t* coins,
                                 size_t coins_size) {
    dispatch_t d;
    if (dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(pk, pk_size, d.sizes.public_key) || !valid(sk, sk_size, d.sizes.secret_key) ||
        !valid(coins, coins_size, 64))
        return PQC_ERROR_BUFFER_SIZE;
    if (pqc_mlkem_device_flow_enabled())
        return pqc_mlkem_flow_run(parameter, 0, pk, sk, 0, 0, 0, 0, coins) == 0 ? PQC_SUCCESS
                                                                                : PQC_ERROR_CRYPTO;
    return d.keypair(pk, sk, coins) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mlkem_npu_encaps_derand(pqc_mlkem_parameter_t parameter,
                                uint8_t* ct,
                                size_t ct_size,
                                uint8_t* ss,
                                size_t ss_size,
                                const uint8_t* pk,
                                size_t pk_size,
                                const uint8_t* coins,
                                size_t coins_size) {
    dispatch_t d;
    if (dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(ct, ct_size, d.sizes.ciphertext) || !valid(ss, ss_size, d.sizes.shared_secret) ||
        !valid(pk, pk_size, d.sizes.public_key) || !valid(coins, coins_size, 32))
        return PQC_ERROR_BUFFER_SIZE;
    if (pqc_mlkem_device_flow_enabled())
        return pqc_mlkem_flow_run(parameter, 1, 0, 0, ct, ss, pk, 0, coins) == 0 ? PQC_SUCCESS
                                                                                 : PQC_ERROR_CRYPTO;
    return d.encaps(ct, ss, pk, coins) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mlkem_npu_decaps(pqc_mlkem_parameter_t parameter,
                         uint8_t* ss,
                         size_t ss_size,
                         const uint8_t* ct,
                         size_t ct_size,
                         const uint8_t* sk,
                         size_t sk_size) {
    dispatch_t d;
    if (dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(ss, ss_size, d.sizes.shared_secret) || !valid(ct, ct_size, d.sizes.ciphertext) ||
        !valid(sk, sk_size, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    if (pqc_mlkem_device_flow_enabled())
        return pqc_mlkem_flow_run(parameter, 2, 0, 0, 0, ss, sk, ct, 0) == 0 ? PQC_SUCCESS
                                                                             : PQC_ERROR_CRYPTO;
    return d.decaps(ss, ct, sk) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}
