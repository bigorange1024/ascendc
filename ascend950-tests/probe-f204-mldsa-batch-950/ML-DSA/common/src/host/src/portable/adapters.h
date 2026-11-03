/**
 * Portable 适配层声明：把参考实现接到 Host 测试框架。
 */
#ifndef ASCEND_PQC_PORTABLE_ADAPTERS_H
#define ASCEND_PQC_PORTABLE_ADAPTERS_H

#include <stddef.h>
#include <stdint.h>

#define DECLARE_MLKEM_ADAPTER(level)                                                               \
    int pqc_internal_mlkem##level##_keypair(uint8_t*, uint8_t*);                                   \
    int pqc_internal_mlkem##level##_keypair_derand(uint8_t*, uint8_t*, const uint8_t*);            \
    int pqc_internal_mlkem##level##_encaps(uint8_t*, uint8_t*, const uint8_t*);                    \
    int pqc_internal_mlkem##level##_encaps_derand(                                                 \
        uint8_t*, uint8_t*, const uint8_t*, const uint8_t*);                                       \
    int pqc_internal_mlkem##level##_decaps(uint8_t*, const uint8_t*, const uint8_t*)

DECLARE_MLKEM_ADAPTER(512);
DECLARE_MLKEM_ADAPTER(768);
DECLARE_MLKEM_ADAPTER(1024);

#define DECLARE_NPU_MLKEM_ADAPTER(level)                                                           \
    int pqc_internal_npu_mlkem##level##_keypair_derand(uint8_t*, uint8_t*, const uint8_t*);        \
    int pqc_internal_npu_mlkem##level##_encaps_derand(                                             \
        uint8_t*, uint8_t*, const uint8_t*, const uint8_t*);                                       \
    int pqc_internal_npu_mlkem##level##_decaps(uint8_t*, const uint8_t*, const uint8_t*)

DECLARE_NPU_MLKEM_ADAPTER(512);
DECLARE_NPU_MLKEM_ADAPTER(768);
DECLARE_NPU_MLKEM_ADAPTER(1024);

#define DECLARE_MLDSA_ADAPTER(level)                                                               \
    int pqc_internal_mldsa##level##_keypair(uint8_t*, uint8_t*);                                   \
    int pqc_internal_mldsa##level##_keypair_from_seed(uint8_t*, uint8_t*, const uint8_t*);         \
    int pqc_internal_mldsa##level##_sign(                                                          \
        uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*);                 \
    int pqc_internal_mldsa##level##_sign_with_randomness(                                          \
        uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*, const uint8_t*); \
    int pqc_internal_mldsa##level##_verify(                                                        \
        const uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*)

DECLARE_MLDSA_ADAPTER(44);
DECLARE_MLDSA_ADAPTER(65);
DECLARE_MLDSA_ADAPTER(87);

#define DECLARE_NPU_MLDSA_ADAPTER(level)                                                           \
    int pqc_internal_npu_mldsa##level##_keypair(uint8_t*, uint8_t*);                               \
    int pqc_internal_npu_mldsa##level##_keypair_from_seed(uint8_t*, uint8_t*, const uint8_t*);     \
    int pqc_internal_npu_mldsa##level##_sign(                                                      \
        uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*);                 \
    int pqc_internal_npu_mldsa##level##_sign_with_randomness(                                      \
        uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*, const uint8_t*); \
    int pqc_internal_npu_mldsa##level##_verify(                                                    \
        const uint8_t*, const uint8_t*, size_t, const uint8_t*, size_t, const uint8_t*)

DECLARE_NPU_MLDSA_ADAPTER(44);
DECLARE_NPU_MLDSA_ADAPTER(65);
DECLARE_NPU_MLDSA_ADAPTER(87);

int pqc_internal_randombytes(uint8_t* output, size_t output_size);

#endif
