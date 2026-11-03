/**
 * SHA3 批处理 Host C API 声明。
 *
 * 独立 SHA3 基准或采样旁路使用；Sign/Verify 主 KPI 不经过本头。
 */
#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Experimental Ascend950 backend. Explicit unsupported choices return errors.
 * Caller initializes ACL and selects the device. One context per concurrent call.
 * Lengths are uniform within a batch; byte buffers contain no caller padding.
 * MMAD_PROBE only: outputBytes denotes TOTAL raw INT32 bytes, not per state. */
typedef struct PqcSha3Context PqcSha3Context;
typedef enum {
    PQC_SHAKE128,
    PQC_SHAKE256,
    PQC_SHA3_224,
    PQC_SHA3_256,
    PQC_SHA3_384,
    PQC_SHA3_512,
    PQC_KECCAK_F1600,
    PQC_KECCAK_THETA,
    PQC_KECCAK_MMAD_PROBE
} PqcSha3Algorithm;
typedef struct {
    uint32_t mapping;  /* 2 Direct-2, 3 Split-3, 4 radix-4 expanded REQ8 */
    uint32_t local;    /* 1 local; 0 GM. Raw probe only: 2 local-in/GM-out, 3 GM-in/local-out. */
    uint32_t pingpong; /* two independent groups per AIV */
    uint32_t groups;   /* 0: query actual AIC count, cap by useful tiles */
    uint32_t debug;    /* 1: round states; 2: first input/column-sum diagnostic frames */
    uint32_t packedVector; /* 0 Cube; 1 legacy packed XOR; 2 single; 3 multi; 4 same-layout packed
                              XOR; 5 fused multi; 6 theta/rho + 24-round fusion */
} PqcSha3Options;
typedef struct {
    double deviceMs, hostMs;
    uint64_t permutations;
    uint32_t groups, launches;
    size_t workspaceBytes;
    uint32_t cubeM, resultLayout, roundStore;
    uint32_t thetaMode, cubeN;
    uint32_t resultType, banks, byteVf, sideNotify, unitFlag;
    uint32_t transpose, mergeGather;
    uint32_t sharedN, sharedFused;
    uint32_t pipelineFlags;
} PqcSha3Timing;
int pqc_sha3_create(PqcSha3Context** context, const PqcSha3Options* options);
void pqc_sha3_destroy(PqcSha3Context* context);
int pqc_sha3_batch(PqcSha3Context* context,
                   PqcSha3Algorithm algorithm,
                   const uint8_t* input,
                   size_t inputBytes,
                   uint8_t* output,
                   size_t outputBytes,
                   size_t batch,
                   PqcSha3Timing* timing);
const char* pqc_sha3_error(const PqcSha3Context* context);
/* Debug dump is [packed group][round][z][32 padded lanes], INT8. */
int pqc_sha3_debug_copy(PqcSha3Context* context, uint8_t* output, size_t bytes);
#ifdef __cplusplus
}
#endif
