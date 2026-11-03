/**
 * Portable 参考实现合集（CPU；对照源）。
 *
 * Host 吞吐 ELF 内部用本文件（或同族 portable）与 NPU 结果交叉校验。
 * 不参与设备 .so 构建；pqc.py build 不编译本文件。
 */
#include "pqc/full.h"
#include "adapters.h"
#include "slh_dsa.h"

#include <string.h>

typedef int (*mlkem_keypair_fn)(uint8_t*, uint8_t*);
typedef int (*mlkem_keypair_derand_fn)(uint8_t*, uint8_t*, const uint8_t*);
typedef int (*mlkem_encaps_fn)(uint8_t*, uint8_t*, const uint8_t*);
typedef int (*mlkem_encaps_derand_fn)(uint8_t*, uint8_t*, const uint8_t*, const uint8_t*);
typedef int (*mlkem_decaps_fn)(uint8_t*, const uint8_t*, const uint8_t*);

typedef struct {
    pqc_mlkem_sizes_t sizes;
    mlkem_keypair_fn keypair;
    mlkem_keypair_derand_fn keypair_derand;
    mlkem_encaps_fn encaps;
    mlkem_encaps_derand_fn encaps_derand;
    mlkem_decaps_fn decaps;
} mlkem_dispatch_t;

static int mlkem_dispatch(pqc_mlkem_parameter_t parameter, mlkem_dispatch_t* d) {
    if (d == NULL) {
        return PQC_ERROR_INVALID_ARGUMENT;
    }
    switch (parameter) {
    case PQC_MLKEM_512:
        d->sizes = (pqc_mlkem_sizes_t){800, 1632, 768, 32};
        d->keypair = pqc_internal_mlkem512_keypair;
        d->keypair_derand = pqc_internal_mlkem512_keypair_derand;
        d->encaps = pqc_internal_mlkem512_encaps;
        d->encaps_derand = pqc_internal_mlkem512_encaps_derand;
        d->decaps = pqc_internal_mlkem512_decaps;
        break;
    case PQC_MLKEM_768:
        d->sizes = (pqc_mlkem_sizes_t){1184, 2400, 1088, 32};
        d->keypair = pqc_internal_mlkem768_keypair;
        d->keypair_derand = pqc_internal_mlkem768_keypair_derand;
        d->encaps = pqc_internal_mlkem768_encaps;
        d->encaps_derand = pqc_internal_mlkem768_encaps_derand;
        d->decaps = pqc_internal_mlkem768_decaps;
        break;
    case PQC_MLKEM_1024:
        d->sizes = (pqc_mlkem_sizes_t){1568, 3168, 1568, 32};
        d->keypair = pqc_internal_mlkem1024_keypair;
        d->keypair_derand = pqc_internal_mlkem1024_keypair_derand;
        d->encaps = pqc_internal_mlkem1024_encaps;
        d->encaps_derand = pqc_internal_mlkem1024_encaps_derand;
        d->decaps = pqc_internal_mlkem1024_decaps;
        break;
    default:
        return PQC_ERROR_INVALID_ARGUMENT;
    }
    return PQC_SUCCESS;
}

static int valid_buffer(const void* buffer, size_t supplied, size_t required) {
    return buffer != NULL && supplied >= required;
}

static const uint8_t* valid_empty_input(const uint8_t* input, size_t size) {
    static const uint8_t empty = 0;
    return size == 0 && input == NULL ? &empty : input;
}

int pqc_mlkem_sizes(pqc_mlkem_parameter_t parameter, pqc_mlkem_sizes_t* sizes) {
    mlkem_dispatch_t d;
    const int rc = mlkem_dispatch(parameter, &d);
    if (rc != PQC_SUCCESS || sizes == NULL) {
        return PQC_ERROR_INVALID_ARGUMENT;
    }
    *sizes = d.sizes;
    return PQC_SUCCESS;
}

int pqc_mlkem_keypair(
    pqc_mlkem_parameter_t parameter, uint8_t* pk, size_t pk_size, uint8_t* sk, size_t sk_size) {
    mlkem_dispatch_t d;
    if (mlkem_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(pk, pk_size, d.sizes.public_key) ||
        !valid_buffer(sk, sk_size, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.keypair(pk, sk) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mlkem_keypair_derand(pqc_mlkem_parameter_t parameter,
                             uint8_t* pk,
                             size_t pk_size,
                             uint8_t* sk,
                             size_t sk_size,
                             const uint8_t* coins,
                             size_t coins_size) {
    mlkem_dispatch_t d;
    if (mlkem_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(pk, pk_size, d.sizes.public_key) ||
        !valid_buffer(sk, sk_size, d.sizes.secret_key) || !valid_buffer(coins, coins_size, 64))
        return PQC_ERROR_BUFFER_SIZE;
    return d.keypair_derand(pk, sk, coins) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mlkem_encaps(pqc_mlkem_parameter_t parameter,
                     uint8_t* ct,
                     size_t ct_size,
                     uint8_t* ss,
                     size_t ss_size,
                     const uint8_t* pk,
                     size_t pk_size) {
    mlkem_dispatch_t d;
    if (mlkem_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(ct, ct_size, d.sizes.ciphertext) ||
        !valid_buffer(ss, ss_size, d.sizes.shared_secret) ||
        !valid_buffer(pk, pk_size, d.sizes.public_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.encaps(ct, ss, pk) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mlkem_encaps_derand(pqc_mlkem_parameter_t parameter,
                            uint8_t* ct,
                            size_t ct_size,
                            uint8_t* ss,
                            size_t ss_size,
                            const uint8_t* pk,
                            size_t pk_size,
                            const uint8_t* coins,
                            size_t coins_size) {
    mlkem_dispatch_t d;
    if (mlkem_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(ct, ct_size, d.sizes.ciphertext) ||
        !valid_buffer(ss, ss_size, d.sizes.shared_secret) ||
        !valid_buffer(pk, pk_size, d.sizes.public_key) || !valid_buffer(coins, coins_size, 32))
        return PQC_ERROR_BUFFER_SIZE;
    return d.encaps_derand(ct, ss, pk, coins) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mlkem_decaps(pqc_mlkem_parameter_t parameter,
                     uint8_t* ss,
                     size_t ss_size,
                     const uint8_t* ct,
                     size_t ct_size,
                     const uint8_t* sk,
                     size_t sk_size) {
    mlkem_dispatch_t d;
    if (mlkem_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(ss, ss_size, d.sizes.shared_secret) ||
        !valid_buffer(ct, ct_size, d.sizes.ciphertext) ||
        !valid_buffer(sk, sk_size, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.decaps(ss, ct, sk) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

typedef int (*mldsa_keypair_fn)(uint8_t*, uint8_t*);
typedef int (*mldsa_keypair_seed_fn)(uint8_t*, uint8_t*, const uint8_t*);
typedef int (*mldsa_sign_fn)(
    uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*);
typedef int (*mldsa_sign_random_fn)(
    uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*, const uint8_t*);
typedef int (*mldsa_verify_fn)(
    const uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*);

typedef struct {
    pqc_mldsa_sizes_t sizes;
    mldsa_keypair_fn keypair;
    mldsa_keypair_seed_fn keypair_from_seed;
    mldsa_sign_fn sign;
    mldsa_sign_random_fn sign_with_randomness;
    mldsa_verify_fn verify;
} mldsa_dispatch_t;

#define SET_MLDSA_DISPATCH(level, pk, sk, sig)                                                     \
    do {                                                                                           \
        d->sizes = (pqc_mldsa_sizes_t){pk, sk, sig, 32, 32};                                       \
        d->keypair = pqc_internal_mldsa##level##_keypair;                                          \
        d->keypair_from_seed = pqc_internal_mldsa##level##_keypair_from_seed;                      \
        d->sign = pqc_internal_mldsa##level##_sign;                                                \
        d->sign_with_randomness = pqc_internal_mldsa##level##_sign_with_randomness;                \
        d->verify = pqc_internal_mldsa##level##_verify;                                            \
    } while (0)

static int mldsa_dispatch(pqc_mldsa_parameter_t parameter, mldsa_dispatch_t* d) {
    if (d == NULL)
        return PQC_ERROR_INVALID_ARGUMENT;
    switch (parameter) {
    case PQC_MLDSA_44:
        SET_MLDSA_DISPATCH(44, 1312, 2560, 2420);
        break;
    case PQC_MLDSA_65:
        SET_MLDSA_DISPATCH(65, 1952, 4032, 3309);
        break;
    case PQC_MLDSA_87:
        SET_MLDSA_DISPATCH(87, 2592, 4896, 4627);
        break;
    default:
        return PQC_ERROR_INVALID_ARGUMENT;
    }
    return PQC_SUCCESS;
}

int pqc_mldsa_sizes(pqc_mldsa_parameter_t parameter, pqc_mldsa_sizes_t* sizes) {
    mldsa_dispatch_t d;
    if (mldsa_dispatch(parameter, &d) != PQC_SUCCESS || sizes == NULL)
        return PQC_ERROR_INVALID_ARGUMENT;
    *sizes = d.sizes;
    return PQC_SUCCESS;
}

int pqc_mldsa_keypair(
    pqc_mldsa_parameter_t parameter, uint8_t* pk, size_t pk_size, uint8_t* sk, size_t sk_size) {
    mldsa_dispatch_t d;
    if (mldsa_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(pk, pk_size, d.sizes.public_key) ||
        !valid_buffer(sk, sk_size, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.keypair(pk, sk) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_keypair_from_seed(pqc_mldsa_parameter_t parameter,
                                uint8_t* pk,
                                size_t pk_size,
                                uint8_t* sk,
                                size_t sk_size,
                                const uint8_t* seed,
                                size_t seed_size) {
    mldsa_dispatch_t d;
    if (mldsa_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(pk, pk_size, d.sizes.public_key) ||
        !valid_buffer(sk, sk_size, d.sizes.secret_key) ||
        !valid_buffer(seed, seed_size, d.sizes.seed))
        return PQC_ERROR_BUFFER_SIZE;
    return d.keypair_from_seed(pk, sk, seed) == 0 ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_sign(pqc_mldsa_parameter_t parameter,
                   uint8_t* sig,
                   size_t sig_size,
                   const uint8_t* message,
                   size_t message_size,
                   const uint8_t* context,
                   size_t context_size,
                   const uint8_t* sk,
                   size_t sk_size) {
    mldsa_dispatch_t d;
    message = valid_empty_input(message, message_size);
    context = valid_empty_input(context, context_size);
    if (mldsa_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (message == NULL || context == NULL || context_size > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(sig, sig_size, d.sizes.signature) ||
        !valid_buffer(sk, sk_size, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.sign(sig, message, message_size, context, context_size, sk) == 0 ? PQC_SUCCESS
                                                                              : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_sign_with_randomness(pqc_mldsa_parameter_t parameter,
                                   uint8_t* sig,
                                   size_t sig_size,
                                   const uint8_t* message,
                                   size_t message_size,
                                   const uint8_t* context,
                                   size_t context_size,
                                   const uint8_t* randomness,
                                   size_t randomness_size,
                                   const uint8_t* sk,
                                   size_t sk_size) {
    mldsa_dispatch_t d;
    message = valid_empty_input(message, message_size);
    context = valid_empty_input(context, context_size);
    if (mldsa_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (message == NULL || context == NULL || context_size > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(sig, sig_size, d.sizes.signature) ||
        !valid_buffer(randomness, randomness_size, d.sizes.randomness) ||
        !valid_buffer(sk, sk_size, d.sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.sign_with_randomness(
               sig, message, message_size, context, context_size, randomness, sk) == 0
               ? PQC_SUCCESS
               : PQC_ERROR_CRYPTO;
}

int pqc_mldsa_verify(pqc_mldsa_parameter_t parameter,
                     const uint8_t* sig,
                     size_t sig_size,
                     const uint8_t* message,
                     size_t message_size,
                     const uint8_t* context,
                     size_t context_size,
                     const uint8_t* pk,
                     size_t pk_size) {
    mldsa_dispatch_t d;
    message = valid_empty_input(message, message_size);
    context = valid_empty_input(context, context_size);
    if (mldsa_dispatch(parameter, &d) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (message == NULL || context == NULL || context_size > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(sig, sig_size, d.sizes.signature) || sig_size != d.sizes.signature ||
        !valid_buffer(pk, pk_size, d.sizes.public_key))
        return PQC_ERROR_BUFFER_SIZE;
    return d.verify(sig, message, message_size, context, context_size, pk) == 0 ? PQC_SUCCESS
                                                                                : PQC_ERROR_VERIFY;
}

static const slh_param_t* slh_parameter(pqc_slhdsa_parameter_t parameter) {
    switch (parameter) {
    case PQC_SLHDSA_SHA2_128S:
        return &slh_dsa_sha2_128s;
    case PQC_SLHDSA_SHAKE_128S:
        return &slh_dsa_shake_128s;
    case PQC_SLHDSA_SHA2_128F:
        return &slh_dsa_sha2_128f;
    case PQC_SLHDSA_SHAKE_128F:
        return &slh_dsa_shake_128f;
    case PQC_SLHDSA_SHA2_192S:
        return &slh_dsa_sha2_192s;
    case PQC_SLHDSA_SHAKE_192S:
        return &slh_dsa_shake_192s;
    case PQC_SLHDSA_SHA2_192F:
        return &slh_dsa_sha2_192f;
    case PQC_SLHDSA_SHAKE_192F:
        return &slh_dsa_shake_192f;
    case PQC_SLHDSA_SHA2_256S:
        return &slh_dsa_sha2_256s;
    case PQC_SLHDSA_SHAKE_256S:
        return &slh_dsa_shake_256s;
    case PQC_SLHDSA_SHA2_256F:
        return &slh_dsa_sha2_256f;
    case PQC_SLHDSA_SHAKE_256F:
        return &slh_dsa_shake_256f;
    default:
        return NULL;
    }
}

const char* pqc_slhdsa_name(pqc_slhdsa_parameter_t parameter) {
    const slh_param_t* p = slh_parameter(parameter);
    return p == NULL ? NULL : slh_alg_id(p);
}

int pqc_slhdsa_sizes(pqc_slhdsa_parameter_t parameter, pqc_slhdsa_sizes_t* sizes) {
    const slh_param_t* p = slh_parameter(parameter);
    if (p == NULL || sizes == NULL)
        return PQC_ERROR_INVALID_ARGUMENT;
    sizes->public_key = slh_pk_sz(p);
    sizes->secret_key = slh_sk_sz(p);
    sizes->signature = slh_sig_sz(p);
    sizes->security_bytes = sizes->secret_key / 4;
    sizes->keygen_seed = 3 * sizes->security_bytes;
    return PQC_SUCCESS;
}

int pqc_slhdsa_keypair_from_seed(pqc_slhdsa_parameter_t parameter,
                                 uint8_t* pk,
                                 size_t pk_size,
                                 uint8_t* sk,
                                 size_t sk_size,
                                 const uint8_t* seed,
                                 size_t seed_size) {
    const slh_param_t* p = slh_parameter(parameter);
    pqc_slhdsa_sizes_t sizes;
    if (p == NULL || pqc_slhdsa_sizes(parameter, &sizes) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(pk, pk_size, sizes.public_key) ||
        !valid_buffer(sk, sk_size, sizes.secret_key) ||
        !valid_buffer(seed, seed_size, sizes.keygen_seed))
        return PQC_ERROR_BUFFER_SIZE;
    return slh_keygen_internal(
               sk, pk, seed, seed + sizes.security_bytes, seed + 2 * sizes.security_bytes, p) == 0
               ? PQC_SUCCESS
               : PQC_ERROR_CRYPTO;
}

int pqc_slhdsa_keypair(
    pqc_slhdsa_parameter_t parameter, uint8_t* pk, size_t pk_size, uint8_t* sk, size_t sk_size) {
    uint8_t seed[96];
    pqc_slhdsa_sizes_t sizes;
    if (pqc_slhdsa_sizes(parameter, &sizes) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (pqc_internal_randombytes(seed, sizes.keygen_seed) != 0)
        return PQC_ERROR_RANDOM;
    return pqc_slhdsa_keypair_from_seed(
        parameter, pk, pk_size, sk, sk_size, seed, sizes.keygen_seed);
}

static int slh_sign_common(pqc_slhdsa_parameter_t parameter,
                           int deterministic,
                           uint8_t* sig,
                           size_t sig_size,
                           const uint8_t* message,
                           size_t message_size,
                           const uint8_t* context,
                           size_t context_size,
                           const uint8_t* sk,
                           size_t sk_size) {
    const slh_param_t* p = slh_parameter(parameter);
    pqc_slhdsa_sizes_t sizes;
    uint8_t randomness[32];
    const uint8_t* addrnd = NULL;
    size_t written;
    message = valid_empty_input(message, message_size);
    context = valid_empty_input(context, context_size);
    if (p == NULL || pqc_slhdsa_sizes(parameter, &sizes) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (message == NULL || context == NULL || context_size > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(sig, sig_size, sizes.signature) ||
        !valid_buffer(sk, sk_size, sizes.secret_key))
        return PQC_ERROR_BUFFER_SIZE;
    if (!deterministic) {
        if (pqc_internal_randombytes(randomness, sizes.security_bytes) != 0)
            return PQC_ERROR_RANDOM;
        addrnd = randomness;
    }
    written = slh_sign(sig, message, message_size, context, context_size, sk, addrnd, p);
    return written == sizes.signature ? PQC_SUCCESS : PQC_ERROR_CRYPTO;
}

int pqc_slhdsa_sign(pqc_slhdsa_parameter_t parameter,
                    uint8_t* sig,
                    size_t sig_size,
                    const uint8_t* message,
                    size_t message_size,
                    const uint8_t* context,
                    size_t context_size,
                    const uint8_t* sk,
                    size_t sk_size) {
    return slh_sign_common(
        parameter, 0, sig, sig_size, message, message_size, context, context_size, sk, sk_size);
}

int pqc_slhdsa_sign_deterministic(pqc_slhdsa_parameter_t parameter,
                                  uint8_t* sig,
                                  size_t sig_size,
                                  const uint8_t* message,
                                  size_t message_size,
                                  const uint8_t* context,
                                  size_t context_size,
                                  const uint8_t* sk,
                                  size_t sk_size) {
    return slh_sign_common(
        parameter, 1, sig, sig_size, message, message_size, context, context_size, sk, sk_size);
}

int pqc_slhdsa_verify(pqc_slhdsa_parameter_t parameter,
                      const uint8_t* sig,
                      size_t sig_size,
                      const uint8_t* message,
                      size_t message_size,
                      const uint8_t* context,
                      size_t context_size,
                      const uint8_t* pk,
                      size_t pk_size) {
    const slh_param_t* p = slh_parameter(parameter);
    pqc_slhdsa_sizes_t sizes;
    message = valid_empty_input(message, message_size);
    context = valid_empty_input(context, context_size);
    if (p == NULL || pqc_slhdsa_sizes(parameter, &sizes) != PQC_SUCCESS)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (message == NULL || context == NULL || context_size > 255)
        return PQC_ERROR_INVALID_ARGUMENT;
    if (!valid_buffer(sig, sig_size, sizes.signature) || sig_size != sizes.signature ||
        !valid_buffer(pk, pk_size, sizes.public_key))
        return PQC_ERROR_BUFFER_SIZE;
    return slh_verify(message, message_size, sig, sig_size, context, context_size, pk, p)
               ? PQC_SUCCESS
               : PQC_ERROR_VERIFY;
}
