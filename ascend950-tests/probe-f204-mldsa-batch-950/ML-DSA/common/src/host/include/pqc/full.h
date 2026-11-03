/**
 * Portable / Host 公共类型与 API 声明（pqc/full.h）。
 *
 * 被 mldsa_npu.h / mlkem 对照头依赖；含参数组常量与参考接口原型。
 */
#ifndef ASCEND_PQC_FULL_H
#define ASCEND_PQC_FULL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PQC_SUCCESS = 0,
    PQC_ERROR_INVALID_ARGUMENT = -1,
    PQC_ERROR_BUFFER_SIZE = -2,
    PQC_ERROR_CRYPTO = -3,
    PQC_ERROR_VERIFY = -4,
    PQC_ERROR_RANDOM = -5
} pqc_status_t;

typedef enum {
    PQC_MLKEM_512 = 512,
    PQC_MLKEM_768 = 768,
    PQC_MLKEM_1024 = 1024
} pqc_mlkem_parameter_t;

typedef struct {
    size_t public_key;
    size_t secret_key;
    size_t ciphertext;
    size_t shared_secret;
} pqc_mlkem_sizes_t;

int pqc_mlkem_sizes(pqc_mlkem_parameter_t parameter, pqc_mlkem_sizes_t* sizes);
int pqc_mlkem_keypair(pqc_mlkem_parameter_t parameter,
                      uint8_t* public_key,
                      size_t public_key_size,
                      uint8_t* secret_key,
                      size_t secret_key_size);
int pqc_mlkem_keypair_derand(pqc_mlkem_parameter_t parameter,
                             uint8_t* public_key,
                             size_t public_key_size,
                             uint8_t* secret_key,
                             size_t secret_key_size,
                             const uint8_t* coins,
                             size_t coins_size);
int pqc_mlkem_encaps(pqc_mlkem_parameter_t parameter,
                     uint8_t* ciphertext,
                     size_t ciphertext_size,
                     uint8_t* shared_secret,
                     size_t shared_secret_size,
                     const uint8_t* public_key,
                     size_t public_key_size);
int pqc_mlkem_encaps_derand(pqc_mlkem_parameter_t parameter,
                            uint8_t* ciphertext,
                            size_t ciphertext_size,
                            uint8_t* shared_secret,
                            size_t shared_secret_size,
                            const uint8_t* public_key,
                            size_t public_key_size,
                            const uint8_t* coins,
                            size_t coins_size);
int pqc_mlkem_decaps(pqc_mlkem_parameter_t parameter,
                     uint8_t* shared_secret,
                     size_t shared_secret_size,
                     const uint8_t* ciphertext,
                     size_t ciphertext_size,
                     const uint8_t* secret_key,
                     size_t secret_key_size);

typedef enum {
    PQC_MLDSA_44 = 44,
    PQC_MLDSA_65 = 65,
    PQC_MLDSA_87 = 87
} pqc_mldsa_parameter_t;

typedef struct {
    size_t public_key;
    size_t secret_key;
    size_t signature;
    size_t seed;
    size_t randomness;
} pqc_mldsa_sizes_t;

int pqc_mldsa_sizes(pqc_mldsa_parameter_t parameter, pqc_mldsa_sizes_t* sizes);
int pqc_mldsa_keypair(pqc_mldsa_parameter_t parameter,
                      uint8_t* public_key,
                      size_t public_key_size,
                      uint8_t* secret_key,
                      size_t secret_key_size);
int pqc_mldsa_keypair_from_seed(pqc_mldsa_parameter_t parameter,
                                uint8_t* public_key,
                                size_t public_key_size,
                                uint8_t* secret_key,
                                size_t secret_key_size,
                                const uint8_t* seed,
                                size_t seed_size);
int pqc_mldsa_sign(pqc_mldsa_parameter_t parameter,
                   uint8_t* signature,
                   size_t signature_size,
                   const uint8_t* message,
                   size_t message_size,
                   const uint8_t* context,
                   size_t context_size,
                   const uint8_t* secret_key,
                   size_t secret_key_size);
int pqc_mldsa_sign_with_randomness(pqc_mldsa_parameter_t parameter,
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
int pqc_mldsa_verify(pqc_mldsa_parameter_t parameter,
                     const uint8_t* signature,
                     size_t signature_size,
                     const uint8_t* message,
                     size_t message_size,
                     const uint8_t* context,
                     size_t context_size,
                     const uint8_t* public_key,
                     size_t public_key_size);

typedef enum {
    PQC_SLHDSA_SHA2_128S = 0,
    PQC_SLHDSA_SHAKE_128S,
    PQC_SLHDSA_SHA2_128F,
    PQC_SLHDSA_SHAKE_128F,
    PQC_SLHDSA_SHA2_192S,
    PQC_SLHDSA_SHAKE_192S,
    PQC_SLHDSA_SHA2_192F,
    PQC_SLHDSA_SHAKE_192F,
    PQC_SLHDSA_SHA2_256S,
    PQC_SLHDSA_SHAKE_256S,
    PQC_SLHDSA_SHA2_256F,
    PQC_SLHDSA_SHAKE_256F
} pqc_slhdsa_parameter_t;

typedef struct {
    size_t public_key;
    size_t secret_key;
    size_t signature;
    size_t security_bytes;
    size_t keygen_seed;
} pqc_slhdsa_sizes_t;

const char* pqc_slhdsa_name(pqc_slhdsa_parameter_t parameter);
int pqc_slhdsa_sizes(pqc_slhdsa_parameter_t parameter, pqc_slhdsa_sizes_t* sizes);
int pqc_slhdsa_keypair(pqc_slhdsa_parameter_t parameter,
                       uint8_t* public_key,
                       size_t public_key_size,
                       uint8_t* secret_key,
                       size_t secret_key_size);
int pqc_slhdsa_keypair_from_seed(pqc_slhdsa_parameter_t parameter,
                                 uint8_t* public_key,
                                 size_t public_key_size,
                                 uint8_t* secret_key,
                                 size_t secret_key_size,
                                 const uint8_t* seed,
                                 size_t seed_size);
int pqc_slhdsa_sign(pqc_slhdsa_parameter_t parameter,
                    uint8_t* signature,
                    size_t signature_size,
                    const uint8_t* message,
                    size_t message_size,
                    const uint8_t* context,
                    size_t context_size,
                    const uint8_t* secret_key,
                    size_t secret_key_size);
int pqc_slhdsa_sign_deterministic(pqc_slhdsa_parameter_t parameter,
                                  uint8_t* signature,
                                  size_t signature_size,
                                  const uint8_t* message,
                                  size_t message_size,
                                  const uint8_t* context,
                                  size_t context_size,
                                  const uint8_t* secret_key,
                                  size_t secret_key_size);
int pqc_slhdsa_verify(pqc_slhdsa_parameter_t parameter,
                      const uint8_t* signature,
                      size_t signature_size,
                      const uint8_t* message,
                      size_t message_size,
                      const uint8_t* context,
                      size_t context_size,
                      const uint8_t* public_key,
                      size_t public_key_size);

#ifdef __cplusplus
}
#endif

#endif
