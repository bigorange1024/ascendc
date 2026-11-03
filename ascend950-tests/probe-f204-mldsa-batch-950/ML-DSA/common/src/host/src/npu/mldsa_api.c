/**
 * ML-DSA NPU Host C API 实现（对照源）。
 *
 * 对外：pqc_mldsa_npu_execute_batch / keypair / sign / verify 等。
 * Sign/Verify 批：转入 PqcMldsaBatchRuntime（independent_batch）。
 * KeyGen 批：转入 backend RunKeygenBatch。
 * 正式 ELF 在 runtime.tar.gz；pqc.py build 不重链本文件。
 */
#include "../portable/adapters.h"
#include "mldsa_backend_runtime.h"
#include "pqc/mldsa_npu.h"

typedef int (*keypair_fn)(uint8_t*, uint8_t*);
typedef int (*keypair_seed_fn)(uint8_t*, uint8_t*, const uint8_t*);
typedef int (*sign_fn)(uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*);
typedef int (*sign_random_fn)(
    uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*, const uint8_t*);
typedef int (*verify_fn)(
    const uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*);

typedef struct {
    pqc_mldsa_sizes_t sizes;
    keypair_fn keypair;
    keypair_seed_fn keypair_from_seed;
    sign_fn sign;
    sign_random_fn sign_with_randomness;
    verify_fn verify;
} dispatch_t;

#define SET_DISPATCH(level, pk, sk, sig)                                                           \
    do {                                                                                           \
        d->sizes = (pqc_mldsa_sizes_t){pk, sk, sig, 32, 32};                                       \
        d->keypair = pqc_internal_npu_mldsa##level##_keypair;                                      \
        d->keypair_from_seed = pqc_internal_npu_mldsa##level##_keypair_from_seed;                  \
        d->sign = pqc_internal_npu_mldsa##level##_sign;                                            \
        d->sign_with_randomness = pqc_internal_npu_mldsa##level##_sign_with_randomness;            \
        d->verify = pqc_internal_npu_mldsa##level##_verify;                                        \
    } while (0)

static int dispatch(pqc_mldsa_parameter_t parameter, dispatch_t* d) {
    if (d == NULL)
        return PQC_ERROR_INVALID_ARGUMENT;
    switch (parameter) {
    case PQC_MLDSA_44:
        SET_DISPATCH(44, 1312, 2560, 2420);
        break;
    case PQC_MLDSA_65:
        SET_DISPATCH(65, 1952, 4032, 3309);
        break;
    case PQC_MLDSA_87:
        SET_DISPATCH(87, 2592, 4896, 4627);
        break;
    default:
        return PQC_ERROR_INVALID_ARGUMENT;
    }
    return PQC_SUCCESS;
}

static int valid(const void* buffer, size_t supplied, size_t required) {
    return buffer != NULL && supplied >= required;
}

static const uint8_t* valid_empty(const uint8_t* buffer, size_t size) {
    static const uint8_t empty = 0;
    return size == 0 && buffer == NULL ? &empty : buffer;
}

int pqc_mldsa_npu_initialize(void) {
    return pqc_mldsa_npu_backend_initialize() == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

void pqc_mldsa_npu_finalize(void) {
    pqc_mldsa_npu_backend_finalize();
}

int pqc_mldsa_npu_capacity(void) {
    return pqc_mldsa_npu_backend_capacity();
}

int pqc_mldsa_npu_statistics(pqc_mldsa_npu_statistics_t* statistics) {
    if (statistics == NULL)
        return PQC_ERROR_INVALID_ARGUMENT;
    return pqc_mldsa_npu_backend_statistics(&statistics->ntt_launches,
                                            &statistics->intt_launches,
                                            &statistics->pointwise_launches,
                                            &statistics->pointwise_acc_launches,
                                            &statistics->fused_launches,
                                            &statistics->polynomials,
                                            &statistics->padded_polynomials,
                                            &statistics->batches,
                                            &statistics->full_batches,
                                            &statistics->maximum_batch,
                                            &statistics->reject_launches,
                                            &statistics->reject_candidates,
                                            &statistics->reject_s2,
                                            &statistics->reject_z,
                                            &statistics->reject_t0,
                                            &statistics->keygen_launches,
                                            &statistics->keygen_shake_streams) == 0
               ? PQC_SUCCESS
               : PQC_ERROR_CRYPTO;
}

const char* pqc_mldsa_npu_last_error(void) {
    return pqc_mldsa_npu_backend_last_error();
}

int pqc_mldsa_npu_sizes(pqc_mldsa_parameter_t parameter, pqc_mldsa_sizes_t* sizes) {
    dispatch_t d;
    if (sizes == NULL || dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    *sizes = d.sizes;
    return PQC_SUCCESS;
}

int pqc_mldsa_npu_keypair(
    pqc_mldsa_parameter_t parameter, uint8_t* pk, size_t pkSize, uint8_t* sk, size_t skSize) {
    dispatch_t d;
    if (dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(pk, pkSize, d.sizes.public_key) || !valid(sk, skSize, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.keypair(pk, sk) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_npu_keypair_from_seed(pqc_mldsa_parameter_t parameter,
                                    uint8_t* pk,
                                    size_t pkSize,
                                    uint8_t* sk,
                                    size_t skSize,
                                    const uint8_t* seed,
                                    size_t seedSize) {
    dispatch_t d;
    if (dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(pk, pkSize, d.sizes.public_key) || !valid(sk, skSize, d.sizes.secret_key) ||
        !valid(seed, seedSize, d.sizes.seed))
        return PQC_ERROR_BUFFER_SIZE;
    return d.keypair_from_seed(pk, sk, seed) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_npu_keypair_batch_from_seed(pqc_mldsa_parameter_t parameter,
                                          uint8_t* publicKeys,
                                          size_t publicKeysSize,
                                          uint8_t* secretKeys,
                                          size_t secretKeysSize,
                                          const uint8_t* seeds,
                                          size_t seedsSize,
                                          size_t batch) {
    dispatch_t d;
    if (dispatch(parameter, &d) != PQC_SUCCESS || batch == 0 || batch > 4096)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(publicKeys, publicKeysSize, batch * d.sizes.public_key) ||
        !valid(secretKeys, secretKeysSize, batch * d.sizes.secret_key) ||
        !valid(seeds, seedsSize, batch * d.sizes.seed))
        return PQC_ERROR_BUFFER_SIZE;
    return pqc_mldsa_npu_keygen_batch_from_seed(
               publicKeys, secretKeys, seeds, batch, (int) parameter) == 0
               ? PQC_SUCCESS
               : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_npu_sign(pqc_mldsa_parameter_t parameter,
                       uint8_t* signature,
                       size_t signatureSize,
                       const uint8_t* message,
                       size_t messageSize,
                       const uint8_t* context,
                       size_t contextSize,
                       const uint8_t* sk,
                       size_t skSize) {
    dispatch_t d;
    message = valid_empty(message, messageSize);
    context = valid_empty(context, contextSize);
    if (dispatch(parameter, &d) != PQC_SUCCESS || message == NULL || context == NULL ||
        contextSize > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(signature, signatureSize, d.sizes.signature) ||
        !valid(sk, skSize, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.sign(signature, message, messageSize, context, contextSize, sk) == 0
               ? PQC_SUCCESS
               : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_npu_sign_with_randomness(pqc_mldsa_parameter_t parameter,
                                       uint8_t* signature,
                                       size_t signatureSize,
                                       const uint8_t* message,
                                       size_t messageSize,
                                       const uint8_t* context,
                                       size_t contextSize,
                                       const uint8_t* randomness,
                                       size_t randomnessSize,
                                       const uint8_t* sk,
                                       size_t skSize) {
    dispatch_t d;
    message = valid_empty(message, messageSize);
    context = valid_empty(context, contextSize);
    if (dispatch(parameter, &d) != PQC_SUCCESS || message == NULL || context == NULL ||
        contextSize > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(signature, signatureSize, d.sizes.signature) ||
        !valid(randomness, randomnessSize, d.sizes.randomness) ||
        !valid(sk, skSize, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.sign_with_randomness(
               signature, message, messageSize, context, contextSize, randomness, sk) == 0
               ? PQC_SUCCESS
               : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_npu_verify(pqc_mldsa_parameter_t parameter,
                         const uint8_t* signature,
                         size_t signatureSize,
                         const uint8_t* message,
                         size_t messageSize,
                         const uint8_t* context,
                         size_t contextSize,
                         const uint8_t* pk,
                         size_t pkSize) {
    dispatch_t d;
    message = valid_empty(message, messageSize);
    context = valid_empty(context, contextSize);
    if (dispatch(parameter, &d) != PQC_SUCCESS || message == NULL || context == NULL ||
        contextSize > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid(signature, signatureSize, d.sizes.signature) || signatureSize != d.sizes.signature ||
        !valid(pk, pkSize, d.sizes.public_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.verify(signature, message, messageSize, context, contextSize, pk) == 0
               ? PQC_SUCCESS
               : PQC_ERROR_VERIFY;
}
