/**
 * ML-DSA Host 后端大文件（对照源）。
 *
 * 含 portable 参考、批 runtime 衔接、可选 Cube/SHA3 实验路径与大量条件编译。
 * 阅读 950 批吞吐主路径时：优先看 PqcMldsaBatchRuntime + independent_batch；
 * 勿把文件中每一段都当成现行批主路径。
 */
#ifndef PQC_SHA3_R4_MERGE_GATHER
#define PQC_SHA3_R4_MERGE_GATHER 0
#endif
#include "device_erase.hpp"
#include "mldsa_backend_runtime.h"
#include "mldsa_batch_runtime.hpp"
#include "pqc/tiling.hpp"
#include "stage_events.hpp"
#if defined(PQC_CUBE_SMALL_AVAILABLE)
#include "cube_small_runtime.hpp"
#endif
#if defined(PQC_CUBE_INT8_AVAILABLE)
#include "cube_int8_runtime.hpp"
#endif
#if defined(PQC_SHA3_CUBE_ENABLED)
#include "mldsa_sha3_runtime.hpp"
#endif
#if defined(PQC_ASCEND950_CUBE)
#include "mldsa_cube_runtime.hpp"
#endif

#include <acl/acl.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "aclrtlaunch_mldsa_keygen.h"
#include "aclrtlaunch_mldsa_keygen_matrix_pointwise.h"
#include "aclrtlaunch_mldsa_keygen_matrix_product.h"
#include "aclrtlaunch_mldsa_keygen_pack_t.h"
#include "aclrtlaunch_mldsa_poly.h"
#include "aclrtlaunch_mldsa_polyvec.h"
#ifdef PQC_MLDSA_FAST_KEYGEN_AVAILABLE
#ifdef PQC_MLDSA_FAST_AUX_AVAILABLE
#include "aclrtlaunch_mldsa_keygen_hash_batch.h"
#include "aclrtlaunch_mldsa_keygen_noise_batch.h"
#endif
#include "aclrtlaunch_mldsa_keygen_pack_t_fast.h"
#endif
#include "aclrtlaunch_mldsa_keygen_matrix_batch.h"
#include "aclrtlaunch_mldsa_keygen_public_key_hash.h"
#include "aclrtlaunch_mldsa_keygen_s1_ntt.h"
#include "aclrtlaunch_mldsa_keygen_sample.h"
#ifdef PQC_MLDSA_FUSED_MATRIX_AVAILABLE
#include "aclrtlaunch_mldsa_keygen_matrix_batch_fused.h"
#endif
#ifdef PQC_MLDSA_ROW_MATRIX_AVAILABLE
#include "aclrtlaunch_mldsa_keygen_matrix_batch_rows.h"
#endif
#include "aclrtlaunch_mldsa_flow_expand_matrix44.h"
#include "aclrtlaunch_mldsa_flow_prepare_sign44.h"
#include "aclrtlaunch_mldsa_flow_sign44.h"
#include "aclrtlaunch_mldsa_flow_verify44.h"
#include "aclrtlaunch_mldsa_flow_verify_batch44.h"
#include "aclrtlaunch_mldsa_keygen_expand_s.h"
#include "aclrtlaunch_mldsa_keygen_seed_expand.h"
#include "aclrtlaunch_mldsa_reject.h"

#if defined(PQC_ASCEND_SIM)
extern "C" void PQC_ASCEND_NPU_MLDSA44_shake256(uint8_t* output,
                                                size_t outputBytes,
                                                const uint8_t* input,
                                                size_t inputBytes);
#endif

namespace {
aclError LaunchKeygenPackT(uint32_t blocks,
                           aclrtStream stream,
                           void* seed,
                           void* workspace,
                           void* pk,
                           void* sk,
                           void* roots,
                           PqcMldsaKeygenTiling* shape) {
#ifdef PQC_MLDSA_FAST_KEYGEN_AVAILABLE
    const char* raw = std::getenv("PQC_MLDSA_KEYGEN_VECTOR_CODEC");
    if (!raw || std::strcmp(raw, "0") != 0)
        return ACLRT_LAUNCH_KERNEL(mldsa_keygen_pack_t_fast)(
            blocks, stream, seed, workspace, pk, sk, roots, shape);
#endif
    return ACLRT_LAUNCH_KERNEL(mldsa_keygen_pack_t)(
        blocks, stream, seed, workspace, pk, sk, roots, shape);
}
constexpr int kDegree = 256;
constexpr int kQ = 8380417;
constexpr int kMaxLanes = 32;
constexpr int kMaxVectorLength = 7;
constexpr int kSlotCount = 2;
constexpr int kQueueCount = 13;
constexpr int kDefaultCoalesceUs = 5000;
constexpr int kDefaultLatencyMode = 1;
constexpr int kMaximumCoalesceWindows = 20;
constexpr int kRejectPositionSlots = 64;
constexpr int kMaximumK = 8;
constexpr int kMaximumL = 7;
constexpr int kMaximumPublicKeyBytes = 2592;
constexpr int kMaximumSecretKeyBytes = 4896;
constexpr int kMaximumSignatureBytes = 4640;
constexpr int kMaximumKeygenBatch = 4096;
constexpr size_t kMaximumFlowMessageBytes = 1U << 20;
constexpr size_t kMaximumFlowContextBytes = 255;

enum class QueueKind : int {
    Ntt = 0,
    Intt = 1,
    Pointwise = 2,
    Acc4 = 3,
    Acc5 = 4,
    Acc7 = 5,
    PointwiseIntt = 6,
    AccIntt4 = 7,
    AccIntt5 = 8,
    AccIntt7 = 9,
    Reject44 = 10,
    Reject65 = 11,
    Reject87 = 12,
};

struct Request {
    Request() = default;

    Request(int32_t* outputValue,
            const int32_t* lhsValue,
            const int32_t* rhsValue,
            int vectorLengthValue)
        : output(outputValue), lhs(lhsValue), rhs(rhsValue), vectorLength(vectorLengthValue) {}

    int32_t* output = nullptr;
    const int32_t* lhs = nullptr;
    const int32_t* rhs = nullptr;
    int vectorLength = 1;
    bool forceLaneSimd = false;
    int32_t* zOutput = nullptr;
    int32_t* w0Output = nullptr;
    const int32_t* challenge = nullptr;
    const int32_t* s1 = nullptr;
    const int32_t* s2 = nullptr;
    const int32_t* t0 = nullptr;
    const int32_t* y = nullptr;
    const int32_t* w0 = nullptr;
    int* rejectStage = nullptr;
    int k = 0;
    int l = 0;
    int tau = 0;
    int gamma1 = 0;
    int gamma2 = 0;
    int beta = 0;
    bool done = false;
    int status = -1;
    std::condition_variable condition;
};

struct ExecutionSlot {
    bool busy = false;
#if defined(PQC_CUBE_SMALL_AVAILABLE)
    pqc_cube_small::Runtime smallCube;
#endif
#if defined(PQC_CUBE_INT8_AVAILABLE)
    pqc_cube_int8::Runtime int8Cube;
#endif
#if defined(PQC_SHA3_CUBE_ENABLED)
    MldsaSha3Runtime sha3;
#endif
#if defined(PQC_ASCEND950_CUBE)
    MldsaCubeRuntime cube;
#endif
    aclrtStream stream = nullptr;
    void* lhsDevice = nullptr;
    void* rhsDevice = nullptr;
    void* outputDevice = nullptr;
    int32_t* lhsHost = nullptr;
    int32_t* rhsHost = nullptr;
    int32_t* outputHost = nullptr;
    void* rejectInputDevice = nullptr;
    void* rejectOutputDevice = nullptr;
    int32_t* rejectInputHost = nullptr;
    int32_t* rejectOutputHost = nullptr;
    PqcPolyTiling* polyTiling = nullptr;
    PqcPolyvecTiling* polyvecTiling = nullptr;
    PqcMldsaRejectTiling* rejectTiling = nullptr;
    void* keygenSeedDevice = nullptr;
    void* keygenWorkspaceDevice = nullptr;
    void* keygenPublicKeyDevice = nullptr;
    void* keygenSecretKeyDevice = nullptr;
    uint8_t* keygenSeedHost = nullptr;
    uint8_t* keygenPublicKeyHost = nullptr;
    uint8_t* keygenSecretKeyHost = nullptr;
    PqcMldsaKeygenTiling* keygenTiling = nullptr;
    void* flowMessageDevice = nullptr;
    void* flowContextDevice = nullptr;
    void* flowKeyDevice = nullptr;
    void* flowSignatureDevice = nullptr;
    void* flowRandomnessDevice = nullptr;
    void* flowWorkspaceDevice = nullptr;
    void* flowStatusDevice = nullptr;
    uint8_t* flowMessageHost = nullptr;
    uint8_t* flowContextHost = nullptr;
    uint8_t* flowKeyHost = nullptr;
    uint8_t* flowSignatureHost = nullptr;
    uint8_t* flowRandomnessHost = nullptr;
    int32_t* flowStatusHost = nullptr;
    PqcMldsaFlowTiling* flowTiling = nullptr;
};

struct State {
    bool initialized = false;
    bool stopping = false;
    int lanes = kMaxLanes;
    int coreGroups = 0;
    int capacity = 0;
    int coalesceUs = kDefaultCoalesceUs;
    bool latencyMode = kDefaultLatencyMode != 0;
    bool coefficientSimd = true;
    int keygenShakeStates = 1;
    int keygenHashStates = 1;
    int keygenCapacity = 16;
    bool keygenCube = false;
    bool keygenSmallCube = false;
    bool keygenVectorNoise = false, keygenVectorHash = false;
    bool keygenFuseMatrix = false;
    bool keygenRowAccum = false;
    bool keygenCubeInverse = false;
    bool keygenInt8Cube = false;
    int smallCubeTile = 32;
    int keygenSha3Cube = 0, sha3Local = 1, sha3Pingpong = 0;
    int cubeGroups = 32;
    int cubeTile = 32;
    aclrtContext context = nullptr;
    void* rootsDevice = nullptr;
    std::array<ExecutionSlot, kSlotCount> slots{};
    PqcMldsaBatchRuntime independentBatch;
    std::mutex slotMutex;
    std::condition_variable slotCondition;
    std::mutex queueMutex;
    std::array<std::condition_variable, kQueueCount> queueConditions{};
    std::array<std::deque<Request*>, kQueueCount> queues{};
    std::array<std::thread, kQueueCount> dispatchers{};
    std::mutex errorMutex;
    std::string error;
    std::atomic<uint64_t> nttLaunches{0};
    std::atomic<uint64_t> inttLaunches{0};
    std::atomic<uint64_t> pointwiseLaunches{0};
    std::atomic<uint64_t> pointwiseAccLaunches{0};
    std::atomic<uint64_t> fusedLaunches{0};
    std::atomic<uint64_t> polynomials{0};
    std::atomic<uint64_t> paddedPolynomials{0};
    std::atomic<uint64_t> batches{0};
    std::atomic<uint64_t> fullBatches{0};
    std::atomic<uint64_t> maximumBatch{0};
    std::atomic<uint64_t> rejectLaunches{0};
    std::atomic<uint64_t> rejectCandidates{0};
    std::atomic<uint64_t> rejectS2{0};
    std::atomic<uint64_t> rejectZ{0};
    std::atomic<uint64_t> rejectT0{0};
    std::atomic<uint64_t> keygenLaunches{0};
    std::atomic<uint64_t> keygenShakeStreams{0};
};

State& GetState() {
    static State state;
    return state;
}

aclError CopyMemory(void* destination,
                    size_t destinationBytes,
                    const void* source,
                    size_t bytes,
                    aclrtMemcpyKind kind,
                    aclrtStream stream) {
#if defined(PQC_ASCEND_SIM)
    // C310 SIM can execute an asynchronous DMA after an AIV task submitted
    // later to the same logical stream. Synchronous transfers are required
    // for simulator correctness; hardware keeps the pipelined async path.
    (void) stream;
    return aclrtMemcpy(destination, destinationBytes, source, bytes, kind);
#else
    return aclrtMemcpyAsync(destination, destinationBytes, source, bytes, kind, stream);
#endif
}

void SetError(State& state, const std::string& message) {
    std::lock_guard<std::mutex> lock(state.errorMutex);
    state.error = message;
}

int Fail(State& state, const char* operation, aclError error) {
    SetError(state,
             std::string(operation) + ": aclError=" + std::to_string(static_cast<int>(error)));
    return -1;
}

int Check(State& state, aclError error, const char* operation) {
    return error == ACL_ERROR_NONE ? 0 : Fail(state, operation, error);
}

int PositiveEnvironment(const char* name, int fallback) {
    const char* raw = std::getenv(name);
    if (raw == nullptr || raw[0] == '\0')
        return fallback;
    char* end = nullptr;
    const long value = std::strtol(raw, &end, 10);
    if (end == raw || *end != '\0' || value <= 0 || value > 1000000L)
        return -1;
    return static_cast<int>(value);
}

int NonnegativeEnvironment(const char* name, int fallback) {
    const char* raw = std::getenv(name);
    if (raw == nullptr || raw[0] == '\0')
        return fallback;
    char* end = nullptr;
    const long value = std::strtol(raw, &end, 10);
    if (end == raw || *end != '\0' || value < 0 || value > 1000000L)
        return -1;
    return static_cast<int>(value);
}

int BinaryEnvironment(const char* name, int fallback) {
    const char* raw = std::getenv(name);
    if (raw == nullptr || raw[0] == '\0')
        return fallback;
    if (raw[0] == '0' && raw[1] == '\0')
        return 0;
    if (raw[0] == '1' && raw[1] == '\0')
        return 1;
    return -1;
}

constexpr uint32_t ReverseEightBits(uint32_t value) {
    uint32_t result = 0;
    for (int bit = 0; bit < 8; ++bit)
        result = (result << 1) | ((value >> bit) & 1U);
    return result;
}

constexpr int32_t ModularPower(int32_t base, uint32_t exponent) {
    int64_t result = 1;
    int64_t factor = base;
    while (exponent != 0) {
        if ((exponent & 1U) != 0)
            result = (result * factor) % kQ;
        factor = (factor * factor) % kQ;
        exponent >>= 1;
    }
    return static_cast<int32_t>(result);
}

constexpr std::array<int32_t, ascend_pqc::kMldsaRootPayloadElements> BuildRoots() {
    std::array<int32_t, ascend_pqc::kMldsaRootPayloadElements> roots{};
    for (uint32_t i = 1; i < ascend_pqc::kMldsaBaseRootCount; ++i)
        roots[i] = ModularPower(1753, ReverseEightBits(i));

    // Every small stage is packed independently as 128 left operands followed
    // by 128 right operands.  Expand its lane-wise roots once so no runtime
    // root generation or broadcast is needed by the kernel.
    int output = ascend_pqc::kMldsaForwardSmallRootOffset;
    for (int len = 8; len >= 1; len >>= 1) {
        const int stageBase = 128 / len;
        int block = 0;
        for (int start = 0; start < ascend_pqc::kPolynomialDegree; start += 2 * len, ++block) {
            for (int local = 0; local < len; ++local)
                roots[output++] = roots[stageBase + block];
        }
    }

    output = ascend_pqc::kMldsaInverseSmallRootOffset;
    for (int len = 1; len <= 8; len <<= 1) {
        const int stageHigh = 256 / len - 1;
        int block = 0;
        for (int start = 0; start < ascend_pqc::kPolynomialDegree; start += 2 * len, ++block) {
            for (int local = 0; local < len; ++local) {
                const int32_t root = roots[stageHigh - block];
                roots[output++] = root == 0 ? 0 : kQ - root;
            }
        }
    }

    output = ascend_pqc::kMldsaForwardWideRootOffset;
    int rootIndex = 1;
    for (int len = 128; len >= 16; len >>= 1) {
        for (int start = 0; start < ascend_pqc::kPolynomialDegree; start += 2 * len) {
            const int32_t root = roots[rootIndex++];
            for (int local = 0; local < len; ++local)
                roots[output++] = root;
        }
    }

    output = ascend_pqc::kMldsaInverseWideRootOffset;
    rootIndex = 15;
    for (int len = 16; len <= 128; len <<= 1) {
        for (int start = 0; start < ascend_pqc::kPolynomialDegree; start += 2 * len) {
            const int32_t root = roots[rootIndex--];
            const int32_t inverseRoot = root == 0 ? 0 : kQ - root;
            for (int local = 0; local < len; ++local)
                roots[output++] = inverseRoot;
        }
    }

    // Balanced base-128 digits, stored high-to-low in four planes. Fixed
    // ML-DSA roots therefore need no runtime digit extraction, and each
    // Horner step can combine radix multiplication and the signed digit
    // product before one exact reduce32.
    for (int index = 0; index < ascend_pqc::kMldsaRootValueCount; ++index) {
        int32_t value = roots[index];
        int32_t digits[4]{};
        for (int digit = 3; digit >= 1; --digit) {
            const int32_t quotient = (value + 64) >> 7;
            digits[digit] = value - (quotient << 7);
            value = quotient;
        }
        digits[0] = value;
        for (int digit = 0; digit < 4; ++digit) {
            roots[ascend_pqc::kMldsaBalancedRootOffset + digit * ascend_pqc::kMldsaRootValueCount +
                  index] = digits[digit];
        }
    }

    // Gather consumes byte offsets.  For each stage, pack all a/b operands and
    // provide the inverse destination map that restores natural order.
    int stage = 0;
    for (int len = 8; len >= 1; len >>= 1, ++stage) {
        const int gatherBase =
            ascend_pqc::kMldsaGatherLutOffset + stage * ascend_pqc::kMldsaStagePackedElements;
        const int restoreBase = ascend_pqc::kMldsaGatherLutOffset +
                                ascend_pqc::kMldsaRestoreLutLocalOffset +
                                stage * ascend_pqc::kMldsaStagePackedElements;
        int pair = 0;
        for (int start = 0; start < ascend_pqc::kPolynomialDegree; start += 2 * len) {
            for (int local = 0; local < len; ++local, ++pair) {
                const int a = start + local;
                const int b = start + len + local;
                roots[gatherBase + pair] = a * static_cast<int>(sizeof(int32_t));
                roots[gatherBase + ascend_pqc::kMldsaSmallStageElements + pair] =
                    b * static_cast<int>(sizeof(int32_t));
                roots[restoreBase + a] = pair * static_cast<int>(sizeof(int32_t));
                roots[restoreBase + b] = (ascend_pqc::kMldsaSmallStageElements + pair) *
                                         static_cast<int>(sizeof(int32_t));
            }
        }
    }

    // Each row gathers one negacyclic rotation from a local
    // [secret | -secret] buffer. Byte offsets select the negative half for
    // wrapped coefficients, so the runtime sparse product has no unaligned
    // sub-vector access and no per-coefficient sign branch.
    for (int position = 0; position < ascend_pqc::kPolynomialDegree; ++position) {
        for (int coefficient = 0; coefficient < ascend_pqc::kPolynomialDegree; ++coefficient) {
            const bool wraps = coefficient < position;
            const int source = (coefficient - position) & 255;
            const int localIndex = source + (wraps ? ascend_pqc::kPolynomialDegree : 0);
            roots[ascend_pqc::kMldsaRejectRotationLutOffset +
                  position * ascend_pqc::kPolynomialDegree + coefficient] =
                localIndex * static_cast<int>(sizeof(int32_t));
        }
    }
    // Public immutable shuffle/rotation/round-constant payload, uploaded once.
    constexpr uint32_t rho[25] = {0,  1,  62, 28, 27, 36, 44, 6,  55, 20, 3,  10, 43,
                                  25, 39, 41, 45, 15, 21, 8,  18, 2,  61, 56, 14};
    constexpr uint32_t rcLo[24] = {0x00000001U, 0x00008082U, 0x0000808aU, 0x80008000U, 0x0000808bU,
                                   0x80000001U, 0x80008081U, 0x00008009U, 0x0000008aU, 0x00000088U,
                                   0x80008009U, 0x8000000aU, 0x8000808bU, 0x0000008bU, 0x00008089U,
                                   0x00008003U, 0x00008002U, 0x00000080U, 0x0000800aU, 0x8000000aU,
                                   0x80008081U, 0x00008080U, 0x80000001U, 0x80008008U};
    constexpr uint32_t rcHi[24] = {0x00000000U, 0x00000000U, 0x80000000U, 0x80000000U, 0x00000000U,
                                   0x00000000U, 0x80000000U, 0x80000000U, 0x00000000U, 0x00000000U,
                                   0x00000000U, 0x00000000U, 0x00000000U, 0x80000000U, 0x80000000U,
                                   0x80000000U, 0x80000000U, 0x80000000U, 0x00000000U, 0x80000000U,
                                   0x80000000U, 0x80000000U, 0x00000000U, 0x80000000U};
    constexpr int base = ascend_pqc::kMldsaKeccakTableOffset;
    for (uint32_t lane = 0; lane < 25; ++lane) {
        const uint32_t x = lane % 5, y = lane / 5, destination = y + 5 * ((2 * x + 3 * y) % 5),
                       rotation = rho[lane];
        for (uint32_t half = 0; half < 2; ++half) {
            const uint32_t i = 2 * lane + half, d = 2 * destination + half;
            for (uint32_t row = 1; row <= 4; ++row)
                roots[base + (row - 1) * 64 + i] = (i + row * 10) % 50;
            roots[base + 4 * 64 + i] = 2 * ((x + 4) % 5) + half;
            roots[base + 5 * 64 + i] = 2 * ((x + 1) % 5) + half;
            roots[base + 6 * 64 + i] = 2 * ((x + 1) % 5) + (half ^ 1U);
            const uint32_t source = 2 * lane + (half ^ (rotation >= 32 ? 1U : 0U));
            roots[base + 7 * 64 + d] = source;
            roots[base + 8 * 64 + d] = source ^ 1U;
            roots[base + 9 * 64 + d] = rotation & 31U;
            roots[base + 10 * 64 + d] = 32U - (rotation & 31U);
            roots[base + 11 * 64 + d] = (rotation & 31U) == 0 ? 0U : 0xffffffffU;
            roots[base + 12 * 64 + i] = 2 * (5 * y + (x + 1) % 5) + half;
            roots[base + 13 * 64 + i] = 2 * (5 * y + (x + 2) % 5) + half;
        }
    }
    for (uint32_t round = 0; round < 24; ++round) {
        roots[base + (14 + round) * 64] = static_cast<int32_t>(rcLo[round]);
        roots[base + (14 + round) * 64 + 1] = static_cast<int32_t>(rcHi[round]);
    }
    return roots;
}

// The complete roots/expanded-small-stage/Gather payload is evaluated by the
// C++ compiler.  Backend initialization only uploads these immutable bytes;
// no modular exponentiation or LUT construction remains in the runtime path.
constexpr auto kPrecomputedMldsaRootPayload = BuildRoots();

int32_t Canonical(int32_t value) {
    // FIPS 204 reduce32 specialized for q = 2^23 - 8191.  For every int32
    // input the rounded 2^23 quotient leaves a remainder in (-q, q), so one
    // sign-mask addition canonicalizes it.  This removes an integer division
    // from every coefficient packed for the device.
    const int32_t quotient =
        static_cast<int32_t>((static_cast<int64_t>(value) + (static_cast<int64_t>(1) << 22)) >> 23);
    int32_t reduced = value - quotient * kQ;
    const uint32_t negative = static_cast<uint32_t>(reduced) >> 31;
    reduced += static_cast<int32_t>(negative) * kQ;
    return reduced;
}

size_t MaxBatchElements(const State& state) {
    return static_cast<size_t>(state.capacity) * kDegree;
}

size_t MaxVectorElements(const State& state) {
    return static_cast<size_t>(kMaxVectorLength) * MaxBatchElements(state);
}

size_t MaxRejectInputElements(const State& state) {
    constexpr size_t stride =
        kRejectPositionSlots + static_cast<size_t>(2 * kMaximumL + 3 * kMaximumK) * kDegree;
    return static_cast<size_t>(state.capacity) * stride;
}

size_t MaxRejectOutputElements(const State& state) {
    constexpr size_t stride = static_cast<size_t>(kMaximumL + kMaximumK) * kDegree + 8;
    return static_cast<size_t>(state.capacity) * stride;
}

void FreeSlot(ExecutionSlot& slot) {
#if defined(PQC_CUBE_SMALL_AVAILABLE)
    slot.smallCube.Free();
#endif
#if defined(PQC_CUBE_INT8_AVAILABLE)
    slot.int8Cube.Free();
#endif
#if defined(PQC_SHA3_CUBE_ENABLED)
    slot.sha3.Free();
#endif
#if defined(PQC_ASCEND950_CUBE)
    slot.cube.Free();
#endif
    if (slot.lhsHost != nullptr)
        (void) aclrtFreeHost(slot.lhsHost);
    if (slot.rhsHost != nullptr)
        (void) aclrtFreeHost(slot.rhsHost);
    if (slot.outputHost != nullptr)
        (void) aclrtFreeHost(slot.outputHost);
    if (slot.rejectInputHost != nullptr)
        (void) aclrtFreeHost(slot.rejectInputHost);
    if (slot.rejectOutputHost != nullptr)
        (void) aclrtFreeHost(slot.rejectOutputHost);
    if (slot.polyTiling != nullptr)
        (void) aclrtFreeHost(slot.polyTiling);
    if (slot.polyvecTiling != nullptr)
        (void) aclrtFreeHost(slot.polyvecTiling);
    if (slot.rejectTiling != nullptr)
        (void) aclrtFreeHost(slot.rejectTiling);
    if (slot.keygenSeedHost != nullptr)
        (void) aclrtFreeHost(slot.keygenSeedHost);
    if (slot.keygenPublicKeyHost != nullptr)
        (void) aclrtFreeHost(slot.keygenPublicKeyHost);
    if (slot.keygenSecretKeyHost != nullptr)
        (void) aclrtFreeHost(slot.keygenSecretKeyHost);
    if (slot.keygenTiling != nullptr)
        (void) aclrtFreeHost(slot.keygenTiling);
    if (slot.flowMessageHost != nullptr)
        (void) aclrtFreeHost(slot.flowMessageHost);
    if (slot.flowContextHost != nullptr)
        (void) aclrtFreeHost(slot.flowContextHost);
    if (slot.flowKeyHost != nullptr)
        (void) aclrtFreeHost(slot.flowKeyHost);
    if (slot.flowSignatureHost != nullptr)
        (void) aclrtFreeHost(slot.flowSignatureHost);
    if (slot.flowRandomnessHost != nullptr)
        (void) aclrtFreeHost(slot.flowRandomnessHost);
    if (slot.flowStatusHost != nullptr)
        (void) aclrtFreeHost(slot.flowStatusHost);
    if (slot.flowTiling != nullptr)
        (void) aclrtFreeHost(slot.flowTiling);
    if (slot.lhsDevice != nullptr)
        (void) aclrtFree(slot.lhsDevice);
    if (slot.rhsDevice != nullptr)
        (void) aclrtFree(slot.rhsDevice);
    if (slot.outputDevice != nullptr)
        (void) aclrtFree(slot.outputDevice);
    if (slot.rejectInputDevice != nullptr)
        (void) aclrtFree(slot.rejectInputDevice);
    if (slot.rejectOutputDevice != nullptr)
        (void) aclrtFree(slot.rejectOutputDevice);
    if (slot.keygenSeedDevice != nullptr)
        (void) aclrtFree(slot.keygenSeedDevice);
    if (slot.keygenWorkspaceDevice != nullptr)
        (void) aclrtFree(slot.keygenWorkspaceDevice);
    if (slot.keygenPublicKeyDevice != nullptr)
        (void) aclrtFree(slot.keygenPublicKeyDevice);
    if (slot.keygenSecretKeyDevice != nullptr)
        (void) aclrtFree(slot.keygenSecretKeyDevice);
    if (slot.flowMessageDevice != nullptr)
        (void) aclrtFree(slot.flowMessageDevice);
    if (slot.flowContextDevice != nullptr)
        (void) aclrtFree(slot.flowContextDevice);
    if (slot.flowKeyDevice != nullptr)
        (void) aclrtFree(slot.flowKeyDevice);
    if (slot.flowSignatureDevice != nullptr)
        (void) aclrtFree(slot.flowSignatureDevice);
    if (slot.flowRandomnessDevice != nullptr)
        (void) aclrtFree(slot.flowRandomnessDevice);
    if (slot.flowWorkspaceDevice != nullptr)
        (void) aclrtFree(slot.flowWorkspaceDevice);
    if (slot.flowStatusDevice != nullptr)
        (void) aclrtFree(slot.flowStatusDevice);
    if (slot.stream != nullptr)
        (void) aclrtDestroyStream(slot.stream);
    slot = ExecutionSlot{};
}

void Cleanup(State& state) {
    {
        std::lock_guard<std::mutex> lock(state.queueMutex);
        state.stopping = true;
    }
    for (std::condition_variable& condition : state.queueConditions)
        condition.notify_all();
    for (std::thread& dispatcher : state.dispatchers) {
        if (dispatcher.joinable())
            dispatcher.join();
    }
    if (state.context != nullptr)
        (void) aclrtSetCurrentContext(state.context);
    state.independentBatch.Clear();
    for (ExecutionSlot& slot : state.slots)
        FreeSlot(slot);
    if (state.rootsDevice != nullptr) {
        (void) aclrtFree(state.rootsDevice);
        state.rootsDevice = nullptr;
    }
    if (state.context != nullptr) {
        (void) aclrtDestroyContext(state.context);
        state.context = nullptr;
    }
    if (state.initialized) {
        (void) aclrtResetDevice(0);
        (void) aclFinalize();
    }
    state.initialized = false;
}

ExecutionSlot* AcquireSlot(State& state) {
    std::unique_lock<std::mutex> lock(state.slotMutex);
    state.slotCondition.wait(lock, [&state] {
        for (const ExecutionSlot& slot : state.slots)
            if (!slot.busy)
                return true;
        return false;
    });
    for (ExecutionSlot& slot : state.slots) {
        if (!slot.busy) {
            slot.busy = true;
            return &slot;
        }
    }
    return nullptr;
}

void ReleaseSlot(State& state, ExecutionSlot* slot) {
    {
        std::lock_guard<std::mutex> lock(state.slotMutex);
        slot->busy = false;
    }
    state.slotCondition.notify_one();
}

/** RunRejectBatch：拒绝采样相关批提交（与 RunBatch 分流，保证 GM 可见性语义）。 */
int RunRejectBatch(State& state, const std::vector<Request*>& requests) {
    ExecutionSlot* slot = AcquireSlot(state);
    if (slot == nullptr) {
        SetError(state, "failed to acquire an ML-DSA reject execution slot");
        return -1;
    }
    if (Check(state, aclrtSetCurrentContext(state.context), "aclrtSetCurrentContext(reject)") !=
        0) {
        ReleaseSlot(state, slot);
        return -1;
    }

    const Request& shape = *requests.front();
    const int active = static_cast<int>(requests.size());
    const int inputStride = kRejectPositionSlots + (2 * shape.l + 3 * shape.k) * kDegree;
    const int outputStride = (shape.l + shape.k) * kDegree + 8;
    const size_t inputElements = static_cast<size_t>(active) * inputStride;
    const size_t outputElements = static_cast<size_t>(active) * outputStride;

    const int s1Offset = kRejectPositionSlots;
    const int s2Offset = s1Offset + shape.l * kDegree;
    const int t0Offset = s2Offset + shape.k * kDegree;
    const int yOffset = t0Offset + shape.k * kDegree;
    const int w0Offset = yOffset + shape.l * kDegree;

    int status = 0;
    for (int requestIndex = 0; requestIndex < active; ++requestIndex) {
        const Request& request = *requests[requestIndex];
        if (request.k != shape.k || request.l != shape.l || request.tau != shape.tau ||
            request.gamma1 != shape.gamma1 || request.gamma2 != shape.gamma2 ||
            request.beta != shape.beta) {
            SetError(state, "mixed ML-DSA parameter sets in reject batch");
            status = -1;
            break;
        }
        int32_t* packed = slot->rejectInputHost + static_cast<size_t>(requestIndex) * inputStride;
        int positionCount = 0;
        for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
            const int32_t value = request.challenge[coefficient];
            if (value == 0)
                continue;
            if ((value != 1 && value != -1) || positionCount >= shape.tau) {
                SetError(state, "invalid ML-DSA sparse challenge");
                status = -1;
                break;
            }
            packed[positionCount++] = coefficient | (value < 0 ? 256 : 0);
        }
        if (status != 0)
            break;
        if (positionCount != shape.tau) {
            SetError(state, "ML-DSA challenge weight does not match tau");
            status = -1;
            break;
        }
        std::memcpy(packed + s1Offset,
                    request.s1,
                    static_cast<size_t>(shape.l) * kDegree * sizeof(int32_t));
        std::memcpy(packed + s2Offset,
                    request.s2,
                    static_cast<size_t>(shape.k) * kDegree * sizeof(int32_t));
        std::memcpy(packed + t0Offset,
                    request.t0,
                    static_cast<size_t>(shape.k) * kDegree * sizeof(int32_t));
        std::memcpy(
            packed + yOffset, request.y, static_cast<size_t>(shape.l) * kDegree * sizeof(int32_t));
        std::memcpy(packed + w0Offset,
                    request.w0,
                    static_cast<size_t>(shape.k) * kDegree * sizeof(int32_t));
    }

    if (status == 0 && Check(state,
                             CopyMemory(slot->rejectInputDevice,
                                        MaxRejectInputElements(state) * sizeof(int32_t),
                                        slot->rejectInputHost,
                                        inputElements * sizeof(int32_t),
                                        ACL_MEMCPY_HOST_TO_DEVICE,
                                        slot->stream),
                             "copy ML-DSA reject input") != 0)
        status = -1;

    // Match the proven primitive path: C310 SIM does not reliably order a
    // host-side synchronous copy against work queued on this logical stream.
    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA reject pre-kernel stream synchronize") != 0)
        status = -1;

    if (status == 0) {
        const int blocks = std::min(state.coreGroups * 2, active);
        *slot->rejectTiling = PqcMldsaRejectTiling{active,
                                                   shape.k,
                                                   shape.l,
                                                   shape.tau,
                                                   shape.gamma1,
                                                   shape.gamma2,
                                                   shape.beta,
                                                   inputStride,
                                                   outputStride,
                                                   blocks};
        ACLRT_LAUNCH_KERNEL(mldsa_reject)
        (blocks,
         slot->stream,
         slot->rejectInputDevice,
         slot->rejectOutputDevice,
         state.rootsDevice,
         slot->rejectTiling);
        ++state.rejectLaunches;
        state.rejectCandidates += static_cast<uint64_t>(active);
    }

    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA reject post-kernel stream synchronize") != 0)
        status = -1;
#if defined(PQC_ASCEND_SIM)
    // C310 can report the first stream fence before the final MTE3 write is
    // observable to a following host transfer.  A second simulator-only
    // commit fence removes the timing dependence on incidental host work
    // (for example diagnostic printing between signing attempts).
    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA reject simulator commit synchronize") != 0)
        status = -1;
#endif

    if (status == 0 && Check(state,
                             CopyMemory(slot->rejectOutputHost,
                                        MaxRejectOutputElements(state) * sizeof(int32_t),
                                        slot->rejectOutputDevice,
                                        outputElements * sizeof(int32_t),
                                        ACL_MEMCPY_DEVICE_TO_HOST,
                                        slot->stream),
                             "copy ML-DSA reject output") != 0)
        status = -1;
    if (status == 0 &&
        Check(state, aclrtSynchronizeStream(slot->stream), "ML-DSA reject stream synchronize") != 0)
        status = -1;

    if (status == 0) {
        for (int requestIndex = 0; requestIndex < active; ++requestIndex) {
            Request& request = *requests[requestIndex];
            const int32_t* packed =
                slot->rejectOutputHost + static_cast<size_t>(requestIndex) * outputStride;
            const int rejectStage = packed[(shape.l + shape.k) * kDegree];
            *request.rejectStage = rejectStage;
            if (rejectStage == 0) {
                std::memcpy(request.zOutput,
                            packed,
                            static_cast<size_t>(shape.l) * kDegree * sizeof(int32_t));
                std::memcpy(request.w0Output,
                            packed + shape.l * kDegree,
                            static_cast<size_t>(shape.k) * kDegree * sizeof(int32_t));
            } else if (rejectStage == 1) {
                ++state.rejectS2;
            } else if (rejectStage == 2) {
                ++state.rejectZ;
            } else if (rejectStage == 3) {
                ++state.rejectT0;
            } else {
                SetError(state, "invalid ML-DSA reject stage returned by NPU");
                status = -1;
                break;
            }
        }
        uint64_t observed = state.maximumBatch.load(std::memory_order_relaxed);
        const uint64_t activeUnsigned = static_cast<uint64_t>(active);
        while (observed < activeUnsigned &&
               !state.maximumBatch.compare_exchange_weak(
                   observed, activeUnsigned, std::memory_order_relaxed)) {
        }
    }
    ReleaseSlot(state, slot);
    return status;
}

/**
 * RunBatch：按 QueueKind 提交一小批多项式原语（NTT/INTT/pointwise 等）。
 * 注意：这是细粒度算子队列路径；950 跨请求批吞吐主路径在 PqcMldsaBatchRuntime::Run。
 */
int RunBatch(State& state, QueueKind kind, const std::vector<Request*>& requests) {
    ExecutionSlot* slot = AcquireSlot(state);
    if (slot == nullptr) {
        SetError(state, "failed to acquire an execution slot");
        return -1;
    }
    if (Check(state, aclrtSetCurrentContext(state.context), "aclrtSetCurrentContext") != 0) {
        ReleaseSlot(state, slot);
        return -1;
    }

    const int active = static_cast<int>(requests.size());
    const bool forceLaneSimd = requests.front()->forceLaneSimd;
    const bool coefficientSimd =
        state.coefficientSimd && !forceLaneSimd && active <= state.coreGroups * 2;
    // A small single-flow primitive maps one polynomial to one AIV and uses
    // coefficient SIMD inside that AIV. NTT/INTT (including fused pointwise
    // variants) use stage-specific Gather for the four narrow layers; pure
    // pointwise work is naturally contiguous. Larger waves retain the
    // request-lane layout. This removes the tail padding tax from KeyGen,
    // Sign, and Verify without changing the saturated-throughput path.
    const int executionLanes = coefficientSimd ? 1 : state.lanes;
    const bool polyvec = kind == QueueKind::Acc4 || kind == QueueKind::Acc5 ||
                         kind == QueueKind::Acc7 || kind == QueueKind::AccIntt4 ||
                         kind == QueueKind::AccIntt5 || kind == QueueKind::AccIntt7;
    // Arithmetic kernels are pure-vector: one block maps to one AIV. This
    // avoids launching an idle Cube task and exposes all two AIVs per group.
    const int workersPerBlock = 1;
    const int ordinaryBlocks =
        (active + workersPerBlock * executionLanes - 1) / (workersPerBlock * executionLanes);
    const int launchBlocks = ordinaryBlocks;
    const int processingTiles = ordinaryBlocks * workersPerBlock;
    const int padded = processingTiles * executionLanes;
    const size_t batchElements = static_cast<size_t>(padded) * kDegree;
    const size_t batchBytes = batchElements * sizeof(int32_t);
    const bool fusedInverse = kind == QueueKind::PointwiseIntt || kind == QueueKind::AccIntt4 ||
                              kind == QueueKind::AccIntt5 || kind == QueueKind::AccIntt7;
    const bool usesRhs =
        kind == QueueKind::Pointwise || kind == QueueKind::PointwiseIntt || polyvec;
    const int vectorLength = polyvec ? requests.front()->vectorLength : 1;
    const size_t vectorElements = static_cast<size_t>(vectorLength) * batchElements;
    const size_t vectorBytes = vectorElements * sizeof(int32_t);

    for (int component = 0; component < vectorLength; ++component) {
        for (int aiv = 0; aiv < processingTiles; ++aiv) {
            for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
                const size_t row =
                    static_cast<size_t>(component) * batchElements +
                    (static_cast<size_t>(aiv) * kDegree + coefficient) * executionLanes;
                for (int lane = 0; lane < executionLanes; ++lane) {
                    const int requestIndex = aiv * executionLanes + lane;
                    if (requestIndex >= active)
                        break;
                    const Request& request = *requests[requestIndex];
                    slot->lhsHost[row + lane] =
                        Canonical(request.lhs[component * kDegree + coefficient]);
                    if (usesRhs)
                        slot->rhsHost[row + lane] =
                            Canonical(request.rhs[component * kDegree + coefficient]);
                }
            }
        }
    }
    // A full device wave overwrites every packed coefficient.  Tail waves
    // clear only their inactive lanes instead of streaming over the complete
    // LHS/RHS workspaces before immediately overwriting the active region.
    if (active != padded) {
        for (int component = 0; component < vectorLength; ++component) {
            for (int requestIndex = active; requestIndex < padded; ++requestIndex) {
                const int aiv = requestIndex / executionLanes;
                const int lane = requestIndex % executionLanes;
                for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
                    const size_t row =
                        static_cast<size_t>(component) * batchElements +
                        (static_cast<size_t>(aiv) * kDegree + coefficient) * executionLanes + lane;
                    slot->lhsHost[row] = 0;
                    if (usesRhs)
                        slot->rhsHost[row] = 0;
                }
            }
        }
    }

    int status = 0;
    if (Check(state,
              CopyMemory(slot->lhsDevice,
                         MaxVectorElements(state) * sizeof(int32_t),
                         slot->lhsHost,
                         vectorBytes,
                         ACL_MEMCPY_HOST_TO_DEVICE,
                         slot->stream),
              "copy ML-DSA lhs") != 0)
        status = -1;
    if (status == 0 && usesRhs &&
        Check(state,
              CopyMemory(slot->rhsDevice,
                         MaxVectorElements(state) * sizeof(int32_t),
                         slot->rhsHost,
                         vectorBytes,
                         ACL_MEMCPY_HOST_TO_DEVICE,
                         slot->stream),
              "copy ML-DSA rhs") != 0)
        status = -1;

    // The C310 simulator does not reliably preserve DMA-to-AIV ordering on
    // one logical stream.  Do not launch until all H2D inputs are visible.
    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA pre-kernel stream synchronize") != 0)
        status = -1;

    if (status == 0 && polyvec) {
        *slot->polyvecTiling = PqcPolyvecTiling{padded,
                                                executionLanes,
                                                vectorLength,
                                                processingTiles,
                                                launchBlocks,
                                                fusedInverse ? 1 : 0};
        ACLRT_LAUNCH_KERNEL(mldsa_polyvec)
        (launchBlocks,
         slot->stream,
         slot->lhsDevice,
         slot->rhsDevice,
         slot->outputDevice,
         state.rootsDevice,
         slot->polyvecTiling);
        if (fusedInverse)
            ++state.fusedLaunches;
        else
            ++state.pointwiseAccLaunches;
    } else if (status == 0) {
        const int op = kind == QueueKind::Ntt    ? static_cast<int>(ascend_pqc::PolyOp::ForwardNtt)
                       : kind == QueueKind::Intt ? static_cast<int>(ascend_pqc::PolyOp::InverseNtt)
                       : kind == QueueKind::Pointwise
                           ? static_cast<int>(ascend_pqc::PolyOp::Pointwise)
                           : static_cast<int>(ascend_pqc::PolyOp::PointwiseInverseNtt);
        *slot->polyTiling =
            PqcPolyTiling{padded, executionLanes, processingTiles, launchBlocks, op};
        ACLRT_LAUNCH_KERNEL(mldsa_poly)
        (launchBlocks,
         slot->stream,
         slot->lhsDevice,
         slot->rhsDevice,
         slot->outputDevice,
         state.rootsDevice,
         slot->polyTiling);
        if (kind == QueueKind::Ntt)
            ++state.nttLaunches;
        else if (kind == QueueKind::Intt)
            ++state.inttLaunches;
        else if (kind == QueueKind::Pointwise)
            ++state.pointwiseLaunches;
        else
            ++state.fusedLaunches;
    }

    // C310 SIM can let an immediately queued D2H copy overtake an AIV task
    // even on the same logical stream.  Establish completion explicitly;
    // hardware builds can remove this simulator-only correctness fence.
    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA post-kernel stream synchronize") != 0)
        status = -1;
#if defined(PQC_ASCEND_SIM)
    // See RunRejectBatch: keep simulator GM visibility independent of host
    // timing while leaving the real-device asynchronous graph unchanged.
    if (status == 0 &&
        Check(state, aclrtSynchronizeStream(slot->stream), "ML-DSA simulator commit synchronize") !=
            0)
        status = -1;
#endif

    if (status == 0 && Check(state,
                             CopyMemory(slot->outputHost,
                                        MaxBatchElements(state) * sizeof(int32_t),
                                        slot->outputDevice,
                                        batchBytes,
                                        ACL_MEMCPY_DEVICE_TO_HOST,
                                        slot->stream),
                             "copy ML-DSA output") != 0)
        status = -1;
    if (status == 0 &&
        Check(state, aclrtSynchronizeStream(slot->stream), "ML-DSA stream synchronize") != 0)
        status = -1;

    if (status == 0) {
        for (int aiv = 0; aiv < processingTiles; ++aiv) {
            for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
                const size_t row =
                    (static_cast<size_t>(aiv) * kDegree + coefficient) * executionLanes;
                for (int lane = 0; lane < executionLanes; ++lane) {
                    const int requestIndex = aiv * executionLanes + lane;
                    if (requestIndex >= active)
                        break;
                    requests[requestIndex]->output[coefficient] = slot->outputHost[row + lane];
                }
            }
        }
        state.polynomials += static_cast<uint64_t>(active);
        state.paddedPolynomials += static_cast<uint64_t>(padded);
        ++state.batches;
        if (active == state.capacity)
            ++state.fullBatches;
        uint64_t observed = state.maximumBatch.load(std::memory_order_relaxed);
        const uint64_t activeUnsigned = static_cast<uint64_t>(active);
        while (observed < activeUnsigned &&
               !state.maximumBatch.compare_exchange_weak(
                   observed, activeUnsigned, std::memory_order_relaxed)) {
        }
    }
    ReleaseSlot(state, slot);
    return status;
}

void DispatchLoop(State* statePointer, QueueKind kind) {
    State& state = *statePointer;
    const int queueIndex = static_cast<int>(kind);
    while (true) {
        std::vector<Request*> batch;
        {
            std::unique_lock<std::mutex> lock(state.queueMutex);
            auto& queue = state.queues[queueIndex];
            auto& condition = state.queueConditions[queueIndex];
            condition.wait(lock, [&state, &queue] {
                return state.stopping || !queue.empty();
            });
            if (state.stopping && queue.empty())
                return;

            // The first implementation used one fixed deadline measured from
            // the first arrival.  With hundreds of FIPS frontends contending
            // for CPU time that cut a 960-polynomial device wave into ~100
            // polynomial launches.  Treat coalesceUs as an inter-arrival
            // quiet period instead: every useful arrival extends the window,
            // while the hard deadline bounds a genuinely divergent tail.
            const auto begin = std::chrono::steady_clock::now();
            const auto hardDeadline =
                begin + std::chrono::microseconds(static_cast<int64_t>(state.coalesceUs) *
                                                  kMaximumCoalesceWindows);
            auto quietDeadline = begin + std::chrono::microseconds(state.coalesceUs);
            size_t observed = queue.size();
            while (!state.stopping && queue.size() < static_cast<size_t>(state.capacity)) {
                const auto deadline = std::min(quietDeadline, hardDeadline);
                (void) condition.wait_until(lock, deadline);
                const auto now = std::chrono::steady_clock::now();
                if (queue.size() != observed) {
                    observed = queue.size();
                    quietDeadline = now + std::chrono::microseconds(state.coalesceUs);
                } else if (now >= quietDeadline) {
                    break;
                }
                if (now >= hardDeadline)
                    break;
            }

            const size_t count = std::min(queue.size(), static_cast<size_t>(state.capacity));
            batch.reserve(count);
            for (size_t i = 0; i < count; ++i) {
                batch.push_back(queue.front());
                queue.pop_front();
            }
        }
        const bool reject = kind == QueueKind::Reject44 || kind == QueueKind::Reject65 ||
                            kind == QueueKind::Reject87;
        const int status = reject ? RunRejectBatch(state, batch) : RunBatch(state, kind, batch);
        {
            std::lock_guard<std::mutex> lock(state.queueMutex);
            for (Request* item : batch) {
                item->status = status;
                item->done = true;
                // Notify while queueMutex is still held.  SubmitMany waits on
                // several Request objects in sequence; without this ordering
                // it can observe every done flag and destroy the stack array
                // while this dispatcher is still notifying later entries.
                item->condition.notify_one();
            }
        }
    }
}

int SubmitMany(State& state, QueueKind kind, Request* requests, int requestCount) {
    const int queueIndex = static_cast<int>(kind);
    std::unique_lock<std::mutex> lock(state.queueMutex);
    if (!state.initialized || state.stopping) {
        SetError(state, "ML-DSA NPU backend is not accepting requests");
        return -1;
    }
    if (state.latencyMode) {
        // Single-flow mode deliberately skips the dispatcher quiet window and
        // launches the complete primitive group supplied by the caller.  The
        // queue lock stays held until completion so finalize cannot tear down
        // the context underneath a direct launch.  This mode intentionally
        // serializes callers; multi-request concurrency belongs to throughput
        // mode, where the dispatchers coalesce them.
        std::vector<Request*> batch;
        batch.reserve(static_cast<size_t>(requestCount));
        for (int i = 0; i < requestCount; ++i)
            batch.push_back(&requests[i]);
        const bool reject = kind == QueueKind::Reject44 || kind == QueueKind::Reject65 ||
                            kind == QueueKind::Reject87;
        return reject ? RunRejectBatch(state, batch) : RunBatch(state, kind, batch);
    }
    for (int i = 0; i < requestCount; ++i)
        state.queues[queueIndex].push_back(&requests[i]);
    state.queueConditions[queueIndex].notify_one();
    int status = 0;
    for (int i = 0; i < requestCount; ++i) {
        Request& request = requests[i];
        request.condition.wait(lock, [&request] {
            return request.done;
        });
        if (request.status != 0)
            status = request.status;
    }
    return status;
}

int Submit(State& state, QueueKind kind, Request& request) {
    return SubmitMany(state, kind, &request, 1);
}

int InitializeSlot(State& state, ExecutionSlot& slot) {
    const size_t vectorBytes = MaxVectorElements(state) * sizeof(int32_t);
    const size_t batchBytes = MaxBatchElements(state) * sizeof(int32_t);
    const size_t rejectInputBytes = MaxRejectInputElements(state) * sizeof(int32_t);
    const size_t rejectOutputBytes = MaxRejectOutputElements(state) * sizeof(int32_t);
    if (Check(state, aclrtCreateStream(&slot.stream), "aclrtCreateStream") != 0 ||
        Check(state,
              aclrtMalloc(&slot.lhsDevice, vectorBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA lhs)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.rhsDevice, vectorBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA rhs)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.outputDevice, batchBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA output)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.rejectInputDevice, rejectInputBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA reject input)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.rejectOutputDevice, rejectOutputBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA reject output)") != 0 ||
        Check(state,
              aclrtMalloc(
                  &slot.keygenSeedDevice, state.keygenCapacity * 32U, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA KeyGen seed)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.keygenWorkspaceDevice,
                          state.keygenCapacity * ascend_pqc::kMldsaKeygenWorkspaceBytes,
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA KeyGen workspace)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.keygenPublicKeyDevice,
                          state.keygenCapacity * kMaximumPublicKeyBytes,
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA KeyGen public key)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.keygenSecretKeyDevice,
                          state.keygenCapacity * kMaximumSecretKeyBytes,
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA KeyGen secret key)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.lhsHost), vectorBytes),
              "aclrtMallocHost(ML-DSA lhs)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.rhsHost), vectorBytes),
              "aclrtMallocHost(ML-DSA rhs)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.outputHost), batchBytes),
              "aclrtMallocHost(ML-DSA output)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.rejectInputHost), rejectInputBytes),
              "aclrtMallocHost(ML-DSA reject input)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.rejectOutputHost), rejectOutputBytes),
              "aclrtMallocHost(ML-DSA reject output)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.keygenSeedHost),
                              state.keygenCapacity * 32U),
              "aclrtMallocHost(ML-DSA KeyGen seed)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.keygenPublicKeyHost),
                              state.keygenCapacity * kMaximumPublicKeyBytes),
              "aclrtMallocHost(ML-DSA KeyGen public key)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.keygenSecretKeyHost),
                              state.keygenCapacity * kMaximumSecretKeyBytes),
              "aclrtMallocHost(ML-DSA KeyGen secret key)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.polyTiling), sizeof(*slot.polyTiling)),
              "aclrtMallocHost(ML-DSA poly tiling)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.polyvecTiling),
                              sizeof(*slot.polyvecTiling)),
              "aclrtMallocHost(ML-DSA polyvec tiling)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.rejectTiling),
                              sizeof(*slot.rejectTiling)),
              "aclrtMallocHost(ML-DSA reject tiling)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.keygenTiling),
                              sizeof(*slot.keygenTiling) * 7U),
              "aclrtMallocHost(ML-DSA KeyGen tiling)") != 0 ||
        Check(state,
              aclrtMalloc(
                  &slot.flowMessageDevice, kMaximumFlowMessageBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA flow message)") != 0 ||
        Check(state,
              aclrtMalloc(
                  &slot.flowContextDevice, kMaximumFlowContextBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA flow context)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.flowKeyDevice, kMaximumSecretKeyBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA flow key)") != 0 ||
        Check(state,
              aclrtMalloc(
                  &slot.flowSignatureDevice, kMaximumSignatureBytes, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA flow signature)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.flowRandomnessDevice, 32, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA flow randomness)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.flowWorkspaceDevice,
                          ascend_pqc::kMldsaFlowWorkspaceBytes,
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA flow workspace)") != 0 ||
        Check(state,
              aclrtMalloc(&slot.flowStatusDevice, 512, ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA flow status)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.flowMessageHost),
                              kMaximumFlowMessageBytes),
              "aclrtMallocHost(ML-DSA flow message)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.flowContextHost),
                              kMaximumFlowContextBytes),
              "aclrtMallocHost(ML-DSA flow context)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.flowKeyHost), kMaximumSecretKeyBytes),
              "aclrtMallocHost(ML-DSA flow key)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.flowSignatureHost),
                              kMaximumSignatureBytes),
              "aclrtMallocHost(ML-DSA flow signature)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.flowRandomnessHost), 32),
              "aclrtMallocHost(ML-DSA flow randomness)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.flowStatusHost), 512),
              "aclrtMallocHost(ML-DSA flow status)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void**>(&slot.flowTiling), sizeof(*slot.flowTiling)),
              "aclrtMallocHost(ML-DSA flow tiling)") != 0)
        return -1;
#if defined(PQC_CUBE_SMALL_AVAILABLE)
    if (state.keygenSmallCube &&
        Check(state,
              slot.smallCube.Init(
                  state.keygenCapacity * 8, state.coreGroups, state.smallCubeTile, 8380417),
              "initialize exact small-input Cube NTT") != 0)
        return -1;
#endif
#if defined(PQC_CUBE_INT8_AVAILABLE)
    if (state.keygenInt8Cube &&
        Check(state,
              slot.int8Cube.Init(state.keygenCapacity * 8, state.coreGroups, state.smallCubeTile),
              "initialize exact INT8 Cube inverse NTT") != 0)
        return -1;
#endif
#if defined(PQC_ASCEND950_CUBE)
    if (state.keygenCube && Check(state,
                                  slot.cube.Init(state.keygenCapacity,
                                                 std::min(state.cubeGroups, state.coreGroups),
                                                 state.cubeTile),
                                  "initialize Cube KeyGen tables and buffers") != 0)
        return -1;
#endif
#if defined(PQC_SHA3_CUBE_ENABLED)
    if (state.keygenSha3Cube && Check(state,
                                      slot.sha3.Init(state.keygenCapacity,
                                                     state.coreGroups,
                                                     state.keygenSha3Cube,
                                                     state.sha3Local,
                                                     state.sha3Pingpong),
                                      "initialize independent Cube SHA3 buffers") != 0)
        return -1;
#endif
    return 0;
}

struct MldsaShape {
    int parameterSet;
    int k;
    int l;
    int eta;
    int tau;
    int gamma1;
    int gamma2;
    int beta;
    int omega;
    int publicKeyBytes;
    int secretKeyBytes;
    int signatureBytes;
    int ctildeBytes;
    int etaPackedBytes;
    int zPackedBytes;
    int w1PackedBytes;
};

bool ResolveMldsaShape(int parameterSet, MldsaShape& shape) {
    if (parameterSet == 44) {
        shape = MldsaShape{
            44, 4, 4, 2, 39, 1 << 17, (kQ - 1) / 88, 78, 80, 1312, 2560, 2420, 32, 96, 576, 192};
        return true;
    }
    if (parameterSet == 65) {
        shape = MldsaShape{
            65, 6, 5, 4, 49, 1 << 19, (kQ - 1) / 32, 196, 55, 1952, 4032, 3309, 48, 128, 640, 128};
        return true;
    }
    if (parameterSet == 87) {
        shape = MldsaShape{
            87, 8, 7, 2, 60, 1 << 19, (kQ - 1) / 32, 120, 75, 2592, 4896, 4627, 64, 96, 640, 128};
        return true;
    }
    return false;
}

int KeygenStageShakeStates(const State& state, ascend_pqc::MldsaKeygenStage stage) {
    return stage == ascend_pqc::MldsaKeygenStage::PublicKeyHash ? state.keygenHashStates
                                                                : state.keygenShakeStates;
}

int KeygenStageAivWorkers(const State& state,
                          const MldsaShape& shape,
                          ascend_pqc::MldsaKeygenStage stage,
                          int batch = 1,
                          int widthOverride = 0) {
    int aivTasks = 1;
    switch (stage) {
    case ascend_pqc::MldsaKeygenStage::SeedExpand:
    case ascend_pqc::MldsaKeygenStage::PublicKeyHash:
        aivTasks = 1;
        break;
    case ascend_pqc::MldsaKeygenStage::Sample:
        aivTasks = shape.k * shape.l + shape.l + shape.k;
        break;
    case ascend_pqc::MldsaKeygenStage::S1Ntt:
        aivTasks = shape.l;
        break;
    case ascend_pqc::MldsaKeygenStage::MatrixPointwise:
        aivTasks = shape.k * shape.l;
        break;
    case ascend_pqc::MldsaKeygenStage::MatrixProduct:
    case ascend_pqc::MldsaKeygenStage::PackT:
        aivTasks = shape.k;
        break;
    }
    int totalTasks = aivTasks * batch;
    const int width = widthOverride > 0 ? widthOverride : KeygenStageShakeStates(state, stage);
    if (width > 1 && stage == ascend_pqc::MldsaKeygenStage::Sample) {
        totalTasks = (batch * shape.k * shape.l + width - 1) / width +
                     (batch * (shape.k + shape.l) + width - 1) / width;
    } else if (width > 1 && stage == ascend_pqc::MldsaKeygenStage::PublicKeyHash) {
        totalTasks = (batch + width - 1) / width;
    }
    return std::min(state.coreGroups * ascend_pqc::kAivPerAic, totalTasks);
}

int KeygenShakeStates(const char* name = "PQC_MLDSA_KEYGEN_SHAKE_STATES", int fallback = 1) {
    const int count = PositiveEnvironment(name, fallback);
    if (count < 1 || count > 64 || (count & (count - 1)) != 0)
        return -1;
    return count;
}

/**
 * RunKeygen：单请求 ML-DSA KeyGen 多阶段 Host 编排（采样→矩阵→NTT→打包）。
 * 批吞吐 KeyGen 见 RunKeygenBatch / batch_benchmark。
 */
int RunKeygen(State& state,
              uint8_t* publicKey,
              uint8_t* secretKey,
              const uint8_t seed[32],
              const MldsaShape& shape,
              int32_t* debugWorkspace = nullptr,
              size_t debugWorkspaceElements = 0,
              int debugStartStage = 0) {
    if (shape.parameterSet == 87 && state.keygenHashStates == 64) {
        SetError(
            state,
            "ML-DSA-87 H(pk) width 64 exceeds UB capacity; use PQC_MLDSA_KEYGEN_HASH_STATES<=32");
        return -1;
    }
    const int stageCount = PositiveEnvironment("PQC_MLDSA_KEYGEN_STAGE_COUNT", 7);
    if (stageCount < 1 || stageCount > 7) {
        SetError(state, "PQC_MLDSA_KEYGEN_STAGE_COUNT must be in [1,7]");
        return -1;
    }
    if (debugStartStage < 0 || debugStartStage >= stageCount ||
        (debugStartStage != 0 && debugWorkspace == nullptr)) {
        SetError(state, "invalid ML-DSA KeyGen debug start stage");
        return -1;
    }
    ExecutionSlot* slot = AcquireSlot(state);
    if (slot == nullptr) {
        SetError(state, "failed to acquire an ML-DSA KeyGen execution slot");
        return -1;
    }
    PqcStageEvents stageEvents(slot->stream);
    int status = 0;
    if (Check(state, aclrtSetCurrentContext(state.context), "aclrtSetCurrentContext(KeyGen)") != 0)
        status = -1;
    if (status == 0) {
        std::memcpy(slot->keygenSeedHost, seed, 32);
        if (Check(state,
                  CopyMemory(slot->keygenSeedDevice,
                             32,
                             slot->keygenSeedHost,
                             32,
                             ACL_MEMCPY_HOST_TO_DEVICE,
                             slot->stream),
                  "copy ML-DSA KeyGen seed") != 0)
            status = -1;
    }
#if defined(PQC_ASCEND_SIM)
    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA KeyGen seed commit synchronize") != 0)
        status = -1;
#endif

    if (status == 0 && debugStartStage != 0) {
        const size_t maximumElements =
            static_cast<size_t>(ascend_pqc::kMldsaKeygenWorkspaceBytes) / sizeof(int32_t);
        if (debugWorkspaceElements != maximumElements) {
            SetError(state, "debug stage restart requires the full KeyGen workspace");
            status = -1;
        } else {
            const size_t debugBytes = debugWorkspaceElements * sizeof(int32_t);
            std::memcpy(slot->lhsHost, debugWorkspace, debugBytes);
            std::memcpy(
                slot->keygenPublicKeyHost, publicKey, static_cast<size_t>(shape.publicKeyBytes));
            std::memcpy(
                slot->keygenSecretKeyHost, secretKey, static_cast<size_t>(shape.secretKeyBytes));
            if (Check(state,
                      CopyMemory(slot->keygenWorkspaceDevice,
                                 debugBytes,
                                 slot->lhsHost,
                                 debugBytes,
                                 ACL_MEMCPY_HOST_TO_DEVICE,
                                 slot->stream),
                      "preload ML-DSA KeyGen debug workspace") != 0 ||
                Check(state,
                      CopyMemory(slot->keygenPublicKeyDevice,
                                 shape.publicKeyBytes,
                                 slot->keygenPublicKeyHost,
                                 shape.publicKeyBytes,
                                 ACL_MEMCPY_HOST_TO_DEVICE,
                                 slot->stream),
                      "preload ML-DSA KeyGen debug public key") != 0 ||
                Check(state,
                      CopyMemory(slot->keygenSecretKeyDevice,
                                 shape.secretKeyBytes,
                                 slot->keygenSecretKeyHost,
                                 shape.secretKeyBytes,
                                 ACL_MEMCPY_HOST_TO_DEVICE,
                                 slot->stream),
                      "preload ML-DSA KeyGen debug secret key") != 0)
                status = -1;
        }
    }

    if (status == 0) {
        for (int stage = debugStartStage; stage < stageCount; ++stage) {
            const auto keygenStage = static_cast<ascend_pqc::MldsaKeygenStage>(stage);
            const int stageAivWorkers = KeygenStageAivWorkers(state, shape, keygenStage);
            PqcMldsaKeygenTiling& stageTiling = slot->keygenTiling[stage];
            stageTiling = PqcMldsaKeygenTiling{shape.parameterSet,
                                               shape.k,
                                               shape.l,
                                               shape.eta,
                                               stage,
                                               stageAivWorkers,
                                               shape.publicKeyBytes,
                                               shape.secretKeyBytes,
                                               shape.etaPackedBytes,
                                               1,
                                               KeygenStageShakeStates(state, keygenStage)};
            if (Check(state, stageEvents.record(2 * stage), "KeyGen stage start timestamp") != 0) {
                status = -1;
                break;
            }
            switch (keygenStage) {
            case ascend_pqc::MldsaKeygenStage::SeedExpand:
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_seed_expand)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::Sample:
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_sample)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::S1Ntt:
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_s1_ntt)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::MatrixPointwise:
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_matrix_pointwise)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::MatrixProduct:
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_matrix_product)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::PackT:
                LaunchKeygenPackT(stageAivWorkers,
                                  slot->stream,
                                  slot->keygenSeedDevice,
                                  slot->keygenWorkspaceDevice,
                                  slot->keygenPublicKeyDevice,
                                  slot->keygenSecretKeyDevice,
                                  state.rootsDevice,
                                  &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::PublicKeyHash:
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_public_key_hash)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            }
            if (Check(state, stageEvents.record(2 * stage + 1), "KeyGen stage end timestamp") !=
                0) {
                status = -1;
                break;
            }
#if defined(PQC_ASCEND_SIM)
            // C310 SIM can expose a later kernel's GM reads before an earlier
            // stage has committed its writes even when both were submitted to
            // one logical stream.  The hardware path keeps the fully
            // asynchronous seven-stage graph; simulator correctness requires
            // an explicit stage boundary.
            if (Check(state,
                      aclrtSynchronizeStream(slot->stream),
                      "ML-DSA KeyGen stage synchronize") != 0) {
                status = -1;
                break;
            }
            if (Check(state,
                      aclrtSynchronizeStream(slot->stream),
                      "ML-DSA KeyGen stage commit synchronize") != 0) {
                status = -1;
                break;
            }
#endif
        }
    }

    // C310 SIM does not reliably order a synchronous D2H transfer behind
    // kernels submitted to the logical stream. Hardware orders the D2H
    // copies after those kernels and needs only the final erasure fence.
#if defined(PQC_ASCEND_SIM)
    const bool keygenPreCopyFence = true;
#else
    const bool keygenPreCopyFence = debugWorkspace != nullptr || debugStartStage != 0 ||
                                    BinaryEnvironment("PQC_NPU_STAGE_PROFILE", 0) == 1;
#endif
    if (status == 0 && keygenPreCopyFence &&
        Check(state,
              aclrtSynchronizeStream(slot->stream),
              "ML-DSA KeyGen pre-copy stream synchronize") != 0)
        status = -1;
    if (status == 0 && debugStartStage == 0) {
        const char* names[] = {"seed_expand_sha3",
                               "matrix_and_noise_sampling",
                               "s1_ntt",
                               "matrix_pointwise",
                               "matrix_reduce_intt_add",
                               "round_and_pack",
                               "public_key_hash"};
        if (Check(state,
                  stageEvents.report("KeyGen", names, stageCount),
                  "KeyGen stage elapsed time") != 0)
            status = -1;
    }
    if (status == 0 && debugWorkspace != nullptr) {
        const size_t maximumElements =
            static_cast<size_t>(ascend_pqc::kMldsaKeygenWorkspaceBytes) / sizeof(int32_t);
        if (debugWorkspaceElements > maximumElements) {
            SetError(state, "ML-DSA KeyGen debug workspace is too large");
            status = -1;
        } else {
            const size_t debugBytes = debugWorkspaceElements * sizeof(int32_t);
            if (Check(state,
                      CopyMemory(slot->lhsHost,
                                 MaxVectorElements(state) * sizeof(int32_t),
                                 slot->keygenWorkspaceDevice,
                                 debugBytes,
                                 ACL_MEMCPY_DEVICE_TO_HOST,
                                 slot->stream),
                      "copy ML-DSA KeyGen debug workspace") != 0 ||
                Check(state,
                      aclrtSynchronizeStream(slot->stream),
                      "ML-DSA KeyGen debug stream synchronize") != 0) {
                status = -1;
            } else {
                std::memcpy(debugWorkspace, slot->lhsHost, debugBytes);
            }
        }
    }
    if (status == 0 && Check(state,
                             CopyMemory(slot->keygenPublicKeyHost,
                                        kMaximumPublicKeyBytes,
                                        slot->keygenPublicKeyDevice,
                                        shape.publicKeyBytes,
                                        ACL_MEMCPY_DEVICE_TO_HOST,
                                        slot->stream),
                             "copy ML-DSA KeyGen public key") != 0)
        status = -1;
    if (status == 0 && Check(state,
                             CopyMemory(slot->keygenSecretKeyHost,
                                        kMaximumSecretKeyBytes,
                                        slot->keygenSecretKeyDevice,
                                        shape.secretKeyBytes,
                                        ACL_MEMCPY_DEVICE_TO_HOST,
                                        slot->stream),
                             "copy ML-DSA KeyGen secret key") != 0)
        status = -1;

    // The copies and seven kernels are ordered on one stream.  Erase secret
    // device intermediates after the D2H transfer without adding another
    // synchronization point.
    if (status == 0 && Check(state,
                             aclrtMemsetAsync(slot->keygenSeedDevice, 32, 0, 32, slot->stream),
                             "erase ML-DSA KeyGen seed") != 0)
        status = -1;
    if (status == 0 && Check(state,
                             aclrtMemsetAsync(slot->keygenWorkspaceDevice,
                                              ascend_pqc::kMldsaKeygenWorkspaceBytes,
                                              0,
                                              ascend_pqc::kMldsaKeygenWorkspaceBytes,
                                              slot->stream),
                             "erase ML-DSA KeyGen workspace") != 0)
        status = -1;
    if (status == 0 && Check(state,
                             aclrtMemsetAsync(slot->keygenSecretKeyDevice,
                                              kMaximumSecretKeyBytes,
                                              0,
                                              kMaximumSecretKeyBytes,
                                              slot->stream),
                             "erase ML-DSA KeyGen secret key") != 0)
        status = -1;
    if (status == 0 &&
        Check(state, aclrtSynchronizeStream(slot->stream), "ML-DSA KeyGen stream synchronize") != 0)
        status = -1;
    if (status == 0) {
        std::memcpy(
            publicKey, slot->keygenPublicKeyHost, static_cast<size_t>(shape.publicKeyBytes));
        std::memcpy(
            secretKey, slot->keygenSecretKeyHost, static_cast<size_t>(shape.secretKeyBytes));
        state.keygenLaunches += static_cast<uint64_t>(stageCount);
        if (stageCount >= 1)
            state.keygenShakeStreams += 1;
        if (stageCount >= 2)
            state.keygenShakeStreams +=
                static_cast<uint64_t>(shape.k * shape.l + shape.k + shape.l);
        if (stageCount >= 7)
            state.keygenShakeStreams += 1;
    }
    std::memset(slot->keygenSeedHost, 0, 32);
    std::memset(slot->keygenSecretKeyHost, 0, kMaximumSecretKeyBytes);
    ReleaseSlot(state, slot);
    return status;
}

/**
 * RunKeygenBatch：跨请求 KeyGen 批路径（多 seed → 多密钥对）。
 * batch_benchmark 计时包住本函数（或上层 API）；device_us 仅旁路。
 */
int RunKeygenBatch(State& state,
                   uint8_t* publicKeys,
                   uint8_t* secretKeys,
                   const uint8_t* seeds,
                   size_t batch,
                   const MldsaShape& shape,
                   int32_t* debugWorkspace = nullptr,
                   size_t debugElements = 0,
                   int stageCount = 7) {
    // Batch widths have their own controls. A single-request caller can keep
    // width one even when the same initialized runtime serves wide batches.
    const int batchShakeStates =
        KeygenShakeStates("PQC_MLDSA_BATCH_SHAKE_STATES", state.keygenShakeStates);
    const int batchHashStates =
        KeygenShakeStates("PQC_MLDSA_BATCH_HASH_STATES", state.keygenHashStates);
    if (batchShakeStates < 0 || batchHashStates < 0) {
        SetError(state, "ML-DSA batch SHAKE/HASH states must be powers of two in 1..64");
        return -1;
    }
#ifndef PQC_ASCEND950_VECTOR_KECCAK
    if (batchShakeStates > 1 || batchHashStates > 1) {
        SetError(state, "vector batch KeyGen SHAKE requires an Ascend950 build");
        return -1;
    }
#endif
    if (shape.parameterSet == 87 && batchHashStates == 64) {
        SetError(
            state,
            "ML-DSA-87 H(pk) width 64 exceeds UB capacity; use PQC_MLDSA_KEYGEN_HASH_STATES<=32");
        return -1;
    }
    if (batch == 0 || batch > static_cast<size_t>(state.keygenCapacity)) {
        SetError(state, "ML-DSA KeyGen batch exceeds PQC_MLDSA_KEYGEN_BATCH_CAPACITY (1..4096)");
        return -1;
    }
    if (stageCount < 1 || stageCount > 7 ||
        (debugWorkspace != nullptr &&
         debugElements != batch * ascend_pqc::kMldsaKeygenWorkspaceBytes / sizeof(int32_t))) {
        SetError(state, "invalid batch KeyGen debug shape");
        return -1;
    }
    // Partial-stage diagnostics keep the original stage ordering and workspace
    // contract. Fusion is only applied to the complete non-debug API.
    const bool fuseMatrix = state.keygenFuseMatrix && stageCount == 7 && debugWorkspace == nullptr;
    int extraKeygenLaunches = 0;
    ExecutionSlot* slot = AcquireSlot(state);
    if (slot == nullptr) {
        SetError(state, "failed to acquire an ML-DSA batch KeyGen execution slot");
        return -1;
    }

    const size_t seedBytes = batch * 32U;
    const size_t workspaceBytes =
        batch * static_cast<size_t>(ascend_pqc::kMldsaKeygenWorkspaceBytes);
    const size_t publicKeyBytes = batch * static_cast<size_t>(shape.publicKeyBytes);
    const size_t secretKeyBytes = batch * static_cast<size_t>(shape.secretKeyBytes);
    int status = 0;
    if (Check(state,
              aclrtSetCurrentContext(state.context),
              "aclrtSetCurrentContext(batch KeyGen)") != 0)
        status = -1;
    if (status == 0) {
        std::memcpy(slot->keygenSeedHost, seeds, seedBytes);
        if (Check(state,
                  CopyMemory(slot->keygenSeedDevice,
                             state.keygenCapacity * 32U,
                             slot->keygenSeedHost,
                             seedBytes,
                             ACL_MEMCPY_HOST_TO_DEVICE,
                             slot->stream),
                  "copy ML-DSA batch KeyGen seeds") != 0)
            status = -1;
    }
#if defined(PQC_ASCEND_SIM)
    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA batch KeyGen seed commit synchronize") != 0)
        status = -1;
#endif

    if (status == 0) {
        for (int stage = 0; stage < stageCount; ++stage) {
            const auto keygenStage = static_cast<ascend_pqc::MldsaKeygenStage>(stage);
            const int stageWidth = keygenStage == ascend_pqc::MldsaKeygenStage::PublicKeyHash
                                       ? batchHashStates
                                       : batchShakeStates;
            const int stageAivWorkers = KeygenStageAivWorkers(
                state, shape, keygenStage, static_cast<int>(batch), stageWidth);
            PqcMldsaKeygenTiling& stageTiling = slot->keygenTiling[stage];
            stageTiling = PqcMldsaKeygenTiling{shape.parameterSet,
                                               shape.k,
                                               shape.l,
                                               shape.eta,
                                               stage,
                                               stageAivWorkers,
                                               shape.publicKeyBytes,
                                               shape.secretKeyBytes,
                                               shape.etaPackedBytes,
                                               static_cast<int32_t>(batch),
                                               stageWidth};
            auto expandS = [&]() -> aclError {
#ifdef PQC_MLDSA_FAST_AUX_AVAILABLE
                if (state.keygenVectorNoise)
                    return ACLRT_LAUNCH_KERNEL(mldsa_keygen_noise_batch)(
                        stageAivWorkers,
                        slot->stream,
                        slot->keygenWorkspaceDevice,
                        slot->keygenSecretKeyDevice,
                        &stageTiling);
#endif
                return ACLRT_LAUNCH_KERNEL(mldsa_keygen_expand_s)(stageAivWorkers,
                                                                  slot->stream,
                                                                  slot->keygenSeedDevice,
                                                                  slot->keygenWorkspaceDevice,
                                                                  slot->keygenPublicKeyDevice,
                                                                  slot->keygenSecretKeyDevice,
                                                                  state.rootsDevice,
                                                                  &stageTiling);
            };
#if defined(PQC_MLDSA_FUSED_MATRIX_AVAILABLE) && defined(PQC_CUBE_SMALL_AVAILABLE)
            auto expandMultiply = [&]() -> aclError {
#ifdef PQC_MLDSA_ROW_MATRIX_AVAILABLE
                if (state.keygenRowAccum)
                    return ACLRT_LAUNCH_KERNEL(mldsa_keygen_matrix_batch_rows)(
                        stageAivWorkers, slot->stream, slot->keygenWorkspaceDevice, &stageTiling);
#endif
#ifdef PQC_MLDSA_FUSED_MATRIX_AVAILABLE
                return ACLRT_LAUNCH_KERNEL(mldsa_keygen_matrix_batch_fused)(
                    stageAivWorkers, slot->stream, slot->keygenWorkspaceDevice, &stageTiling);
#else
                return ACL_ERROR_INVALID_PARAM;
#endif
            };
#endif
            switch (keygenStage) {
            case ascend_pqc::MldsaKeygenStage::SeedExpand:
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_seed_expand)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::Sample:
#if defined(PQC_MLDSA_FUSED_MATRIX_AVAILABLE) && defined(PQC_CUBE_SMALL_AVAILABLE)
                if (fuseMatrix) {
                    if (Check(state, expandS(), "fused flow ExpandS") != 0 ||
                        Check(state,
                              slot->smallCube.Transform(slot->stream,
                                                        slot->keygenWorkspaceDevice,
                                                        slot->keygenWorkspaceDevice,
                                                        static_cast<int>(batch) * shape.l,
                                                        1,
                                                        shape.l),
                              "fused flow Cube S1 NTT") != 0 ||
                        Check(state, expandMultiply(), "on-the-fly ExpandA pointwise") != 0)
                        status = -1;
                    ++extraKeygenLaunches;
                    break;
                }
#endif
#if defined(PQC_SHA3_CUBE_ENABLED)
                if (state.keygenSha3Cube) {
                    if (Check(state,
                              slot->sha3.Expand(slot->stream,
                                                slot->keygenWorkspaceDevice,
                                                static_cast<int>(batch),
                                                shape.k,
                                                shape.l),
                              "Cube SHAKE ExpandA") != 0) {
                        status = -1;
                        break;
                    }
                    if (Check(state, expandS(), "ExpandS after Cube ExpandA") != 0)
                        status = -1;
                    break;
                }
#endif
                if (stageWidth > 1 || state.keygenVectorNoise) {
                    const char* vectorMatrix = std::getenv("PQC_MLDSA_BATCH_VECTOR_SAMPLE");
                    if (!vectorMatrix || std::strcmp(vectorMatrix, "0") != 0 ||
                        state.keygenVectorNoise) {
                        if (Check(state,
                                  ACLRT_LAUNCH_KERNEL(mldsa_keygen_matrix_batch)(
                                      stageAivWorkers,
                                      slot->stream,
                                      slot->keygenWorkspaceDevice,
                                      &stageTiling),
                                  "SIMD KeyGen ExpandA") != 0 ||
                            Check(state, expandS(), "ExpandS after SIMD ExpandA") != 0)
                            status = -1;
                        ++extraKeygenLaunches;
                        break;
                    }
                }
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_sample)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::S1Ntt:
                if (fuseMatrix)
                    break;
#if defined(PQC_CUBE_SMALL_AVAILABLE)
                if (state.keygenSmallCube) {
                    if (Check(state,
                              slot->smallCube.Transform(slot->stream,
                                                        slot->keygenWorkspaceDevice,
                                                        slot->keygenWorkspaceDevice,
                                                        static_cast<int>(batch) * shape.l,
                                                        1,
                                                        shape.l),
                              "small-input Cube forward NTT") != 0)
                        status = -1;
                    break;
                }
#endif
#if defined(PQC_ASCEND950_CUBE)
                if (state.keygenCube) {
                    if (Check(state,
                              slot->cube.Transform(slot->stream,
                                                   slot->keygenWorkspaceDevice,
                                                   static_cast<int>(batch),
                                                   shape.k,
                                                   shape.l,
                                                   stageAivWorkers,
                                                   false),
                              "Cube KeyGen transform") != 0)
                        status = -1;
                    break;
                }
#endif
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_s1_ntt)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::MatrixPointwise:
                if (fuseMatrix)
                    break;
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_matrix_pointwise)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::MatrixProduct:
#if defined(PQC_CUBE_INT8_AVAILABLE)
                if (state.keygenInt8Cube) {
                    if (Check(state,
                              slot->int8Cube.Transform(slot->stream,
                                                       slot->keygenWorkspaceDevice,
                                                       slot->keygenWorkspaceDevice,
                                                       static_cast<int>(batch) * shape.k,
                                                       shape.l,
                                                       shape.k,
                                                       state.keygenRowAccum && fuseMatrix),
                              "exact INT8 Cube inverse NTT") != 0)
                        status = -1;
                    break;
                }
#endif
#if defined(PQC_CUBE_SMALL_AVAILABLE)
                if (state.keygenCubeInverse) {
                    if (Check(state,
                              slot->smallCube.Transform(slot->stream,
                                                        slot->keygenWorkspaceDevice,
                                                        slot->keygenWorkspaceDevice,
                                                        static_cast<int>(batch) * shape.k,
                                                        2,
                                                        shape.l,
                                                        4,
                                                        true,
                                                        shape.k,
                                                        state.keygenRowAccum && fuseMatrix),
                              "exact Cube inverse NTT") != 0)
                        status = -1;
                    break;
                }
#endif
#if defined(PQC_ASCEND950_CUBE)
                if (state.keygenCube) {
                    if (Check(state,
                              slot->cube.Transform(slot->stream,
                                                   slot->keygenWorkspaceDevice,
                                                   static_cast<int>(batch),
                                                   shape.k,
                                                   shape.l,
                                                   stageAivWorkers,
                                                   true),
                              "Cube KeyGen transform") != 0)
                        status = -1;
                    break;
                }
#endif
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_matrix_product)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::PackT:
                LaunchKeygenPackT(stageAivWorkers,
                                  slot->stream,
                                  slot->keygenSeedDevice,
                                  slot->keygenWorkspaceDevice,
                                  slot->keygenPublicKeyDevice,
                                  slot->keygenSecretKeyDevice,
                                  state.rootsDevice,
                                  &stageTiling);
                break;
            case ascend_pqc::MldsaKeygenStage::PublicKeyHash:
#ifdef PQC_MLDSA_FAST_AUX_AVAILABLE
                if (state.keygenVectorHash) {
                    if (Check(state,
                              ACLRT_LAUNCH_KERNEL(mldsa_keygen_hash_batch)(
                                  stageAivWorkers,
                                  slot->stream,
                                  slot->keygenPublicKeyDevice,
                                  slot->keygenSecretKeyDevice,
                                  &stageTiling),
                              "SIMD KeyGen H(pk)") != 0)
                        status = -1;
                    break;
                }
#endif
                ACLRT_LAUNCH_KERNEL(mldsa_keygen_public_key_hash)
                (stageAivWorkers,
                 slot->stream,
                 slot->keygenSeedDevice,
                 slot->keygenWorkspaceDevice,
                 slot->keygenPublicKeyDevice,
                 slot->keygenSecretKeyDevice,
                 state.rootsDevice,
                 &stageTiling);
                break;
            }
            if (status != 0)
                break;
#if defined(PQC_ASCEND_SIM)
            if (Check(state,
                      aclrtSynchronizeStream(slot->stream),
                      "ML-DSA batch KeyGen stage synchronize") != 0) {
                status = -1;
                break;
            }
            if (Check(state,
                      aclrtSynchronizeStream(slot->stream),
                      "ML-DSA batch KeyGen stage commit synchronize") != 0) {
                status = -1;
                break;
            }
#endif
        }
    }

#if defined(PQC_ASCEND_SIM)
    const bool batchPreCopyFence = true;
#else
    const bool batchPreCopyFence = debugWorkspace != nullptr;
#endif
    if (status == 0 && batchPreCopyFence &&
        Check(state,
              aclrtSynchronizeStream(slot->stream),
              "ML-DSA batch KeyGen pre-copy synchronize") != 0)
        status = -1;
    if (status == 0 && debugWorkspace != nullptr) {
        constexpr size_t bytes = ascend_pqc::kMldsaKeygenWorkspaceBytes;
        for (size_t request = 0; request < batch; ++request) {
            if (Check(
                    state,
                    CopyMemory(slot->lhsHost,
                               MaxVectorElements(state) * sizeof(int32_t),
                               static_cast<uint8_t*>(slot->keygenWorkspaceDevice) + request * bytes,
                               bytes,
                               ACL_MEMCPY_DEVICE_TO_HOST,
                               slot->stream),
                    "copy batch KeyGen debug workspace") != 0 ||
                Check(state,
                      aclrtSynchronizeStream(slot->stream),
                      "batch KeyGen debug copy synchronize") != 0) {
                status = -1;
                break;
            }
            std::memcpy(debugWorkspace + request * bytes / sizeof(int32_t), slot->lhsHost, bytes);
        }
    }
    if (status == 0 && Check(state,
                             CopyMemory(slot->keygenPublicKeyHost,
                                        state.keygenCapacity * kMaximumPublicKeyBytes,
                                        slot->keygenPublicKeyDevice,
                                        publicKeyBytes,
                                        ACL_MEMCPY_DEVICE_TO_HOST,
                                        slot->stream),
                             "copy ML-DSA batch public keys") != 0)
        status = -1;
    if (status == 0 && Check(state,
                             CopyMemory(slot->keygenSecretKeyHost,
                                        state.keygenCapacity * kMaximumSecretKeyBytes,
                                        slot->keygenSecretKeyDevice,
                                        secretKeyBytes,
                                        ACL_MEMCPY_DEVICE_TO_HOST,
                                        slot->stream),
                             "copy ML-DSA batch secret keys") != 0)
        status = -1;
    if (status == 0 &&
        Check(state,
              aclrtMemsetAsync(
                  slot->keygenSeedDevice, state.keygenCapacity * 32U, 0, seedBytes, slot->stream),
              "erase ML-DSA batch KeyGen seeds") != 0)
        status = -1;
    if (status == 0 &&
        Check(state,
              PqcEraseDevice(
                  slot->keygenWorkspaceDevice, workspaceBytes, slot->stream, state.coreGroups * 2),
              "erase ML-DSA batch KeyGen workspace") != 0)
        status = -1;
    if (status == 0 &&
        Check(state,
              PqcEraseDevice(
                  slot->keygenSecretKeyDevice, secretKeyBytes, slot->stream, state.coreGroups * 2),
              "erase ML-DSA batch secret keys") != 0)
        status = -1;
#if defined(PQC_CUBE_SMALL_AVAILABLE)
    if (state.keygenSmallCube && Check(state,
                                       slot->smallCube.Erase(slot->stream),
                                       "erase small-input Cube NTT intermediates") != 0)
        status = -1;
#endif
#if defined(PQC_CUBE_INT8_AVAILABLE)
    if (state.keygenInt8Cube &&
        Check(state, slot->int8Cube.Erase(slot->stream), "erase INT8 Cube NTT intermediates") != 0)
        status = -1;
#endif
#if defined(PQC_ASCEND950_CUBE)
    if (status == 0 && state.keygenCube &&
        Check(state, slot->cube.Erase(slot->stream, shape.k), "erase Cube KeyGen intermediates") !=
            0)
        status = -1;
#endif
#if defined(PQC_SHA3_CUBE_ENABLED)
    if (state.keygenSha3Cube &&
        Check(state, slot->sha3.Erase(slot->stream), "erase Cube SHA3 intermediates") != 0)
        status = -1;
#endif
    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA batch KeyGen stream synchronize") != 0)
        status = -1;
    if (status == 0) {
        std::memcpy(publicKeys, slot->keygenPublicKeyHost, publicKeyBytes);
        std::memcpy(secretKeys, slot->keygenSecretKeyHost, secretKeyBytes);
        if (state.keygenSmallCube && stageCount >= 3)
            std::fprintf(stderr,
                         "small_cube_forward parameter=%d batch=%zu polynomials=%zu groups=%d "
                         "tile=%d planes=2 exact_bound=2097152\n",
                         shape.parameterSet,
                         batch,
                         batch * shape.l,
                         state.coreGroups,
                         state.smallCubeTile);
        if (state.keygenInt8Cube && stageCount >= 5)
            std::fprintf(stderr,
                         "cube_inverse_int8 parameter=%d batch=%zu polynomials=%zu input_planes=3 "
                         "output_planes=3 concat_k=768 exact_dot_bound=12582912\n",
                         shape.parameterSet,
                         batch,
                         batch * shape.k);
        else if (state.keygenCubeInverse && stageCount >= 5)
            std::fprintf(stderr,
                         "cube_inverse parameter=%d batch=%zu polynomials=%zu digits=4 planes=2 "
                         "exact_dot_bound=16777216\n",
                         shape.parameterSet,
                         batch,
                         batch * shape.k);
        const int cubeTransforms = state.keygenCube ? (stageCount >= 3) + (stageCount >= 5) : 0;
        state.keygenLaunches +=
            stageCount + 2 * cubeTransforms + extraKeygenLaunches - (fuseMatrix ? 1 : 0);
        if (fuseMatrix)
            std::fprintf(stderr,
                         "fused_matrix_pointwise parameter=%d batch=%zu "
                         "intermediate_matrix_write_read_eliminated=1\n",
                         shape.parameterSet,
                         batch);
#if defined(PQC_SHA3_CUBE_ENABLED)
        if (state.keygenSha3Cube && stageCount >= 2) {
            state.keygenLaunches += slot->sha3.launches;
            std::fprintf(
                stderr,
                "cube_shake_expanda mapping=%d local=%d pingpong=%d polynomials=%zu "
                "squeeze_launches=%llu ntt_cube=%d tile_groups=%u result_layout=%u round_store=%u "
                "main_blocks=%u theta_mode=%u result_type=%u banks=%u byte_vf=%u side_notify=%u "
                "unit_flag=%u merge_gather=%u shared_n=%u shared_fused=%u pipeline_flags=%u\n",
                state.keygenSha3Cube,
                state.sha3Local,
                state.sha3Pingpong,
                batch * shape.k * shape.l,
                static_cast<unsigned long long>(slot->sha3.launches),
                state.keygenCube ? 1 : 0,
                slot->sha3.tiling->cubeTileGroups,
                slot->sha3.tiling->cubeResultLayout,
                slot->sha3.tiling->cubeRoundStore,
                slot->sha3.mainBlocks,
                slot->sha3.tiling->cubeThetaMode,
                slot->sha3.tiling->cubeResultType,
                slot->sha3.tiling->banks,
                slot->sha3.tiling->cubeByteNative,
                slot->sha3.tiling->cubeSideNotify,
                slot->sha3.tiling->cubeUnitFlag,
                state.keygenSha3Cube == 4 && !slot->sha3.sharedN && PQC_SHA3_R4_MERGE_GATHER ? 1U
                                                                                             : 0U,
                slot->sha3.sharedN,
                slot->sha3.sharedN ? slot->sha3.sharedFused : 0U,
                slot->sha3.pipelineFlags);
        }
#endif
        if (cubeTransforms != 0) {
            const int forwardPolynomials = stageCount >= 3 ? static_cast<int>(batch) * shape.l : 0;
            const int inversePolynomials = stageCount >= 5 ? static_cast<int>(batch) * shape.k : 0;
            const int maximumDirection = std::max(forwardPolynomials, inversePolynomials);
            std::fprintf(
                stderr,
                "cube_keygen parameter=%d batch=%zu transforms=%d "
                "forward_polynomials=%d inverse_polynomials=%d "
                "groups=%d tile=%d bridges=%d kernel_launches=%d\n",
                shape.parameterSet,
                batch,
                cubeTransforms,
                forwardPolynomials,
                inversePolynomials,
                std::min(state.cubeGroups,
                         std::min(state.coreGroups,
                                  (maximumDirection + state.cubeTile - 1) / state.cubeTile)),
                state.cubeTile,
                2 * cubeTransforms,
                stageCount + 2 * cubeTransforms);
        }
        state.keygenShakeStreams +=
            static_cast<uint64_t>(batch) *
            static_cast<uint64_t>(1 +
                                  (stageCount >= 2 ? shape.k * shape.l + shape.k + shape.l : 0) +
                                  (stageCount == 7 ? 1 : 0));
    }
    std::memset(slot->keygenSeedHost, 0, seedBytes);
    std::memset(slot->keygenSecretKeyHost, 0, secretKeyBytes);
    ReleaseSlot(state, slot);
    return status;
}

int RunFlow(State& state,
            const MldsaShape& shape,
            bool sign,
            uint8_t* signature,
            const uint8_t* message,
            size_t messageBytes,
            const uint8_t* context,
            size_t contextBytes,
            const uint8_t* randomness,
            const uint8_t* key,
            int* attempts) {
    if (messageBytes > kMaximumFlowMessageBytes || contextBytes > kMaximumFlowContextBytes) {
        SetError(state, "ML-DSA device flow input exceeds resident buffer");
        return -1;
    }
    const int maximumFlowWorkers = std::min(16, state.coreGroups * ascend_pqc::kAivPerAic);
    const int flowWorkers = PositiveEnvironment("PQC_MLDSA_FLOW_WORKERS", maximumFlowWorkers);
    if (flowWorkers < 1 || flowWorkers > maximumFlowWorkers) {
        SetError(state, "PQC_MLDSA_FLOW_WORKERS must be 1..min(16, available AIVs)");
        return -1;
    }
    ExecutionSlot* slot = AcquireSlot(state);
    if (slot == nullptr) {
        SetError(state, "failed to acquire an ML-DSA flow execution slot");
        return -1;
    }
    PqcStageEvents stageEvents(slot->stream);
    int status = 0;
    const size_t keyBytes = static_cast<size_t>(sign ? shape.secretKeyBytes : shape.publicKeyBytes);
    void* flowSignatureDevice = slot->flowSignatureDevice;
    const size_t flowSignatureCapacity = kMaximumSignatureBytes;
    if (Check(state, aclrtSetCurrentContext(state.context), "aclrtSetCurrentContext(flow)") != 0)
        status = -1;
    if (status == 0 && messageBytes != 0) {
        std::memcpy(slot->flowMessageHost, message, messageBytes);
        if (Check(state,
                  CopyMemory(slot->flowMessageDevice,
                             kMaximumFlowMessageBytes,
                             slot->flowMessageHost,
                             messageBytes,
                             ACL_MEMCPY_HOST_TO_DEVICE,
                             slot->stream),
                  "copy ML-DSA flow message") != 0)
            status = -1;
    }
    if (status == 0 && contextBytes != 0) {
        std::memcpy(slot->flowContextHost, context, contextBytes);
        if (Check(state,
                  CopyMemory(slot->flowContextDevice,
                             kMaximumFlowContextBytes,
                             slot->flowContextHost,
                             contextBytes,
                             ACL_MEMCPY_HOST_TO_DEVICE,
                             slot->stream),
                  "copy ML-DSA flow context") != 0)
            status = -1;
    }
    if (status == 0) {
        std::memcpy(slot->flowKeyHost, key, keyBytes);
        if (Check(state,
                  CopyMemory(slot->flowKeyDevice,
                             kMaximumSecretKeyBytes,
                             slot->flowKeyHost,
                             keyBytes,
                             ACL_MEMCPY_HOST_TO_DEVICE,
                             slot->stream),
                  "copy ML-DSA flow key") != 0)
            status = -1;
    }
    if (status == 0 && sign) {
        std::memcpy(slot->flowRandomnessHost, randomness, 32);
        if (Check(state,
                  CopyMemory(slot->flowRandomnessDevice,
                             32,
                             slot->flowRandomnessHost,
                             32,
                             ACL_MEMCPY_HOST_TO_DEVICE,
                             slot->stream),
                  "copy ML-DSA flow randomness") != 0)
            status = -1;
    }
    if (status == 0 && !sign) {
        std::memcpy(slot->flowSignatureHost, signature, static_cast<size_t>(shape.signatureBytes));
        if (Check(state,
                  CopyMemory(flowSignatureDevice,
                             flowSignatureCapacity,
                             slot->flowSignatureHost,
                             static_cast<size_t>(shape.signatureBytes),
                             ACL_MEMCPY_HOST_TO_DEVICE,
                             slot->stream),
                  "copy ML-DSA flow signature") != 0)
            status = -1;
    }
    if (status == 0 && (Check(state,
                              aclrtMemsetAsync(slot->flowWorkspaceDevice,
                                               ascend_pqc::kMldsaFlowWorkspaceBytes,
                                               0,
                                               ascend_pqc::kMldsaFlowWorkspaceBytes,
                                               slot->stream),
                              "clear ML-DSA flow workspace") != 0 ||
                        Check(state,
                              aclrtMemsetAsync(slot->flowStatusDevice, 512, 0, 512, slot->stream),
                              "clear ML-DSA flow status") != 0))
        status = -1;
    if (status == 0) {
        const bool flowDebug = BinaryEnvironment("PQC_MLDSA_FLOW_DEBUG", 0) == 1;
        const bool flowSyncProbe = BinaryEnvironment("PQC_MLDSA_FLOW_SYNC_PROBE", 0) == 1;
        const bool flowProfile = BinaryEnvironment("PQC_MLDSA_FLOW_PROFILE", 0) == 1;
        const int maximumAttempts = (65535 - shape.l) / shape.l;
        const int flowMaxAttempts =
            sign ? PositiveEnvironment("PQC_MLDSA_FLOW_MAX_ATTEMPTS", maximumAttempts) : 1;
        const int flowStartAttempt =
            sign ? NonnegativeEnvironment("PQC_MLDSA_FLOW_START_ATTEMPT", 0) : 0;
        if (sign &&
            (flowMaxAttempts <= 0 || flowStartAttempt < 0 || flowStartAttempt >= maximumAttempts ||
             flowMaxAttempts > maximumAttempts - flowStartAttempt)) {
            SetError(state,
                     "ML-DSA Sign attempt range exceeds the parameter-set "
                     "uint16 nonce bound");
            status = -1;
        }
        if (status == 0) {
            *slot->flowTiling = PqcMldsaFlowTiling{
                sign ? static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::Sign)
                     : static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::Verify),
                static_cast<int32_t>(messageBytes),
                static_cast<int32_t>(contextBytes),
                sign ? (flowSyncProbe ? -1 : flowMaxAttempts) : (flowDebug ? 1 : 0),
                flowWorkers,
                flowProfile ? 1 : 0,
                flowStartAttempt,
                shape.parameterSet,
                shape.k,
                shape.l,
                shape.eta,
                shape.tau,
                shape.gamma1,
                shape.gamma2,
                shape.beta,
                shape.omega,
                shape.publicKeyBytes,
                shape.secretKeyBytes,
                shape.signatureBytes,
                shape.ctildeBytes,
                shape.etaPackedBytes,
                shape.zPackedBytes,
                shape.w1PackedBytes};
        }
        if (status == 0 && Check(state, stageEvents.record(0), "flow prepare start timestamp") != 0)
            status = -1;
        if (status == 0 && sign && !flowSyncProbe) {
            ACLRT_LAUNCH_KERNEL(mldsa_flow_prepare_sign44)
            (flowWorkers,
             slot->stream,
             slot->flowMessageDevice,
             slot->flowContextDevice,
             slot->flowKeyDevice,
             flowSignatureDevice,
             slot->flowRandomnessDevice,
             slot->flowWorkspaceDevice,
             state.rootsDevice,
             slot->flowStatusDevice,
             slot->flowTiling);
        } else if (status == 0 && !sign) {
            ACLRT_LAUNCH_KERNEL(mldsa_flow_expand_matrix44)
            (flowWorkers,
             slot->stream,
             slot->flowMessageDevice,
             slot->flowContextDevice,
             slot->flowKeyDevice,
             flowSignatureDevice,
             slot->flowRandomnessDevice,
             slot->flowWorkspaceDevice,
             state.rootsDevice,
             slot->flowStatusDevice,
             slot->flowTiling);
        }
        if (status == 0 && Check(state, stageEvents.record(1), "flow prepare end timestamp") != 0)
            status = -1;
#if defined(PQC_ASCEND_SIM)
        if (status == 0 && Check(state,
                                 aclrtSynchronizeStream(slot->stream),
                                 "ML-DSA flow matrix stage synchronize") != 0)
            status = -1;
#endif
    }
    if (status == 0) {
        if (Check(state, stageEvents.record(2), "flow core start timestamp") != 0)
            status = -1;
    }
    if (status == 0) {
        if (sign) {
            const int signWorkers = std::min(ascend_pqc::kMldsaFlowMaximumSignWorkers, flowWorkers);
            ACLRT_LAUNCH_KERNEL(mldsa_flow_sign44)
            (signWorkers,
             slot->stream,
             slot->flowMessageDevice,
             slot->flowContextDevice,
             slot->flowKeyDevice,
             flowSignatureDevice,
             slot->flowRandomnessDevice,
             slot->flowWorkspaceDevice,
             state.rootsDevice,
             slot->flowStatusDevice,
             slot->flowTiling);
        } else {
            ACLRT_LAUNCH_KERNEL(mldsa_flow_verify44)
            (1,
             slot->stream,
             slot->flowMessageDevice,
             slot->flowContextDevice,
             slot->flowKeyDevice,
             flowSignatureDevice,
             slot->flowRandomnessDevice,
             slot->flowWorkspaceDevice,
             state.rootsDevice,
             slot->flowStatusDevice,
             slot->flowTiling);
        }
        if (Check(state, stageEvents.record(3), "flow core end timestamp") != 0)
            status = -1;
    }
#if !defined(PQC_ASCEND_SIM)
    // Stream order makes both results and erasure visible at one completion
    // point. Status still controls whether a signature reaches the caller.
    if (BinaryEnvironment("PQC_MLDSA_FLOW_DEBUG", 0) == 0 &&
        BinaryEnvironment("PQC_MLDSA_FLOW_PROFILE", 0) == 0 &&
        BinaryEnvironment("PQC_MLDSA_FLOW_SYNC_PROBE", 0) == 0) {
        if (status == 0 && Check(state,
                                 CopyMemory(slot->flowStatusHost,
                                            512,
                                            slot->flowStatusDevice,
                                            512,
                                            ACL_MEMCPY_DEVICE_TO_HOST,
                                            slot->stream),
                                 "copy ML-DSA flow status") != 0)
            status = -1;
        if (status == 0 && sign &&
            Check(state,
                  CopyMemory(slot->flowSignatureHost,
                             kMaximumSignatureBytes,
                             flowSignatureDevice,
                             static_cast<size_t>(shape.signatureBytes),
                             ACL_MEMCPY_DEVICE_TO_HOST,
                             slot->stream),
                  "copy ML-DSA flow signature") != 0)
            status = -1;
        if (Check(state,
                  aclrtMemsetAsync(slot->flowWorkspaceDevice,
                                   ascend_pqc::kMldsaFlowWorkspaceBytes,
                                   0,
                                   ascend_pqc::kMldsaFlowWorkspaceBytes,
                                   slot->stream),
                  "erase ML-DSA flow workspace") != 0)
            status = -1;
        if (Check(state,
                  aclrtMemsetAsync(slot->flowKeyDevice,
                                   kMaximumSecretKeyBytes,
                                   0,
                                   kMaximumSecretKeyBytes,
                                   slot->stream),
                  "erase ML-DSA flow key") != 0)
            status = -1;
        if (Check(state,
                  aclrtMemsetAsync(slot->flowRandomnessDevice, 32, 0, 32, slot->stream),
                  "erase ML-DSA flow randomness") != 0)
            status = -1;
        if (Check(state,
                  aclrtSynchronizeStream(slot->stream),
                  "ML-DSA flow result and erasure synchronize") != 0)
            status = -1;
        if (status == 0) {
            const char* names[] = {sign ? "prepare" : "matrix_expand",
                                   sign ? "rejection_loop" : "verify_core"};
            if (Check(state,
                      stageEvents.report(sign ? "Sign" : "Verify", names, 2),
                      "flow stage elapsed time") != 0)
                status = -1;
        }
        if (status == 0) {
            if (attempts != nullptr)
                *attempts = slot->flowStatusHost[1];
            if (slot->flowStatusHost[0] == 0) {
                if (sign)
                    std::memcpy(signature,
                                slot->flowSignatureHost,
                                static_cast<size_t>(shape.signatureBytes));
            } else {
                SetError(state,
                         "ML-DSA device flow status " + std::to_string(slot->flowStatusHost[0]));
                status = -1;
            }
            state.fusedLaunches += 2;
            state.batches += 2;
            ++state.polynomials;
        }
        std::memset(slot->flowKeyHost, 0, kMaximumSecretKeyBytes);
        std::memset(slot->flowRandomnessHost, 0, 32);
        ReleaseSlot(state, slot);
        return status;
    }
#endif
    if (status == 0 &&
        Check(state, aclrtSynchronizeStream(slot->stream), "ML-DSA flow kernel synchronize") != 0)
        status = -1;
    if (status == 0) {
        const char* names[] = {sign ? "prepare" : "matrix_expand",
                               sign ? "rejection_loop" : "verify_core"};
        if (Check(state,
                  stageEvents.report(sign ? "Sign" : "Verify", names, 2),
                  "flow stage elapsed time") != 0)
            status = -1;
    }
#if defined(PQC_ASCEND_SIM)
    if (status == 0 && Check(state,
                             aclrtSynchronizeStream(slot->stream),
                             "ML-DSA flow simulator commit synchronize") != 0)
        status = -1;
#endif
    if (status == 0 && Check(state,
                             CopyMemory(slot->flowStatusHost,
                                        512,
                                        slot->flowStatusDevice,
                                        512,
                                        ACL_MEMCPY_DEVICE_TO_HOST,
                                        slot->stream),
                             "copy ML-DSA flow status") != 0)
        status = -1;
    if (status == 0 &&
        Check(state, aclrtSynchronizeStream(slot->stream), "ML-DSA flow status copy synchronize") !=
            0)
        status = -1;
    const bool flowDebug = BinaryEnvironment("PQC_MLDSA_FLOW_DEBUG", 0) == 1;
    const bool flowProfile = BinaryEnvironment("PQC_MLDSA_FLOW_PROFILE", 0) == 1;
    if (status == 0 && sign && flowProfile) {
        int prepareExpand = 0;
        int prepareSecret = 0;
        int prepareHashes = 0;
        int prepareTotal = 0;
        for (int worker = 0; worker < 16; ++worker) {
            prepareExpand = std::max(prepareExpand, slot->flowStatusHost[16 + worker]);
            prepareSecret = std::max(prepareSecret, slot->flowStatusHost[32 + worker]);
            prepareHashes = std::max(prepareHashes, slot->flowStatusHost[48 + worker]);
            prepareTotal = std::max(prepareTotal, slot->flowStatusHost[64 + worker]);
        }
        std::fprintf(stdout,
                     "mldsa_prepare_profile_cycles total=%d expanda=%d "
                     "secret_decode_ntt=%d hashes=%d\n"
                     "mldsa_sign_profile_cycles total=%d expandmask_ntt=%d "
                     "matrix_decompose=%d challenge=%d response=%d hint=%d pack=%d\n",
                     prepareTotal,
                     prepareExpand,
                     prepareSecret,
                     prepareHashes,
                     slot->flowStatusHost[2],
                     slot->flowStatusHost[3],
                     slot->flowStatusHost[4],
                     slot->flowStatusHost[5],
                     slot->flowStatusHost[6],
                     slot->flowStatusHost[7],
                     slot->flowStatusHost[8]);
        std::fprintf(stdout,
                     "mldsa_sign_rejection_masks attempts_1_to_8="
                     "%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x\n",
                     static_cast<unsigned>(slot->flowStatusHost[80]),
                     static_cast<unsigned>(slot->flowStatusHost[81]),
                     static_cast<unsigned>(slot->flowStatusHost[82]),
                     static_cast<unsigned>(slot->flowStatusHost[83]),
                     static_cast<unsigned>(slot->flowStatusHost[84]),
                     static_cast<unsigned>(slot->flowStatusHost[85]),
                     static_cast<unsigned>(slot->flowStatusHost[86]),
                     static_cast<unsigned>(slot->flowStatusHost[87]));
    }
    if (status == 0 && flowDebug && !sign &&
        Check(state,
              CopyMemory(slot->flowSignatureHost,
                         kMaximumSignatureBytes,
                         static_cast<uint8_t*>(slot->flowWorkspaceDevice) +
                             ascend_pqc::kMldsaFlowCt0Poly * kDegree * sizeof(int32_t),
                         1280,
                         ACL_MEMCPY_DEVICE_TO_HOST,
                         slot->stream),
              "copy ML-DSA flow diagnostics") != 0)
        status = -1;
    if (status == 0 && flowDebug && !sign &&
        Check(state, aclrtSynchronizeStream(slot->stream), "ML-DSA flow diagnostics synchronize") !=
            0)
        status = -1;
    if (status == 0 && flowDebug && !sign) {
        std::fprintf(stderr, "mldsa_flow_debug=");
        for (int i = 0; i < 1280; ++i)
            std::fprintf(stderr, "%02x", slot->flowSignatureHost[i]);
        std::fprintf(stderr, "\n");
    }
    if (status == 0 && sign && slot->flowStatusHost[0] == 0 &&
        Check(state,
              CopyMemory(slot->flowSignatureHost,
                         kMaximumSignatureBytes,
                         flowSignatureDevice,
                         static_cast<size_t>(shape.signatureBytes),
                         ACL_MEMCPY_DEVICE_TO_HOST,
                         slot->stream),
              "copy ML-DSA flow signature") != 0)
        status = -1;
    if (status == 0 &&
        Check(state, aclrtSynchronizeStream(slot->stream), "ML-DSA flow copy synchronize") != 0)
        status = -1;
    if (status == 0) {
        if (attempts != nullptr)
            *attempts = slot->flowStatusHost[1];
        if (slot->flowStatusHost[0] == 0) {
            if (sign)
                std::memcpy(
                    signature, slot->flowSignatureHost, static_cast<size_t>(shape.signatureBytes));
        } else {
            SetError(state, "ML-DSA device flow status " + std::to_string(slot->flowStatusHost[0]));
            status = -1;
        }
        state.fusedLaunches += 2;
        state.batches += 2;
        ++state.polynomials;
    }
    (void) aclrtMemsetAsync(slot->flowWorkspaceDevice,
                            ascend_pqc::kMldsaFlowWorkspaceBytes,
                            0,
                            ascend_pqc::kMldsaFlowWorkspaceBytes,
                            slot->stream);
    (void) aclrtMemsetAsync(
        slot->flowKeyDevice, kMaximumSecretKeyBytes, 0, kMaximumSecretKeyBytes, slot->stream);
    (void) aclrtMemsetAsync(slot->flowRandomnessDevice, 32, 0, 32, slot->stream);
    (void) aclrtSynchronizeStream(slot->stream);
    std::memset(slot->flowKeyHost, 0, kMaximumSecretKeyBytes);
    std::memset(slot->flowRandomnessHost, 0, 32);
    ReleaseSlot(state, slot);
    return status;
}

} // namespace

extern "C" int pqc_mldsa_npu_backend_initialize(void) {
    State& state = GetState();
    if (state.initialized)
        return 0;
    state.error.clear();
    state.nttLaunches = 0;
    state.inttLaunches = 0;
    state.pointwiseLaunches = 0;
    state.pointwiseAccLaunches = 0;
    state.fusedLaunches = 0;
    state.polynomials = 0;
    state.paddedPolynomials = 0;
    state.batches = 0;
    state.fullBatches = 0;
    state.maximumBatch = 0;
    state.rejectLaunches = 0;
    state.rejectCandidates = 0;
    state.rejectS2 = 0;
    state.rejectZ = 0;
    state.rejectT0 = 0;
    state.keygenLaunches = 0;
    state.keygenShakeStreams = 0;
    state.stopping = false;
    for (auto& queue : state.queues)
        queue.clear();

    state.lanes = PositiveEnvironment("PQC_MLDSA_LANES", kMaxLanes);
    state.coalesceUs = PositiveEnvironment("PQC_MLDSA_COALESCE_US", kDefaultCoalesceUs);
    const int latencyMode = BinaryEnvironment("PQC_MLDSA_LATENCY_MODE", kDefaultLatencyMode);
    const int coefficientSimd = BinaryEnvironment("PQC_MLDSA_COEFFICIENT_SIMD", 1);
    if (state.lanes <= 0 || state.lanes > kMaxLanes || (state.lanes % 8) != 0 ||
        state.coalesceUs <= 0 || latencyMode < 0 || coefficientSimd < 0) {
        SetError(state,
                 "PQC_MLDSA_LANES must be 8, 16, 24, or 32 and "
                 "PQC_MLDSA_COALESCE_US must be positive and "
                 "PQC_MLDSA_LATENCY_MODE/PQC_MLDSA_COEFFICIENT_SIMD "
                 "must be 0 or 1");
        return -1;
    }
    state.latencyMode = latencyMode != 0;
    state.coefficientSimd = coefficientSimd != 0;
    state.keygenCapacity = PositiveEnvironment("PQC_MLDSA_KEYGEN_BATCH_CAPACITY", 16);
    const int vectorNoise = BinaryEnvironment("PQC_MLDSA_KEYGEN_VECTOR_NOISE", 0);
    const int vectorHash = BinaryEnvironment("PQC_MLDSA_KEYGEN_VECTOR_HASH", 0);
    if (vectorNoise < 0 || vectorHash < 0) {
        SetError(state, "KeyGen vector noise/hash must be 0 or 1");
        return -1;
    }
    state.keygenVectorNoise = vectorNoise != 0;
    state.keygenVectorHash = vectorHash != 0;
#ifndef PQC_MLDSA_FAST_AUX_AVAILABLE
    if (state.keygenVectorNoise || state.keygenVectorHash) {
        SetError(state, "KeyGen vector noise/hash requested but not compiled");
        return -1;
    }
#endif
    const int keygenCube = BinaryEnvironment("PQC_MLDSA_KEYGEN_CUBE", 0);
    const int smallCube = BinaryEnvironment("PQC_MLDSA_KEYGEN_SMALL_CUBE", 0);
    state.smallCubeTile = PositiveEnvironment("PQC_MLDSA_SMALL_CUBE_TILE", 32);
    if (smallCube < 0 || (smallCube && keygenCube) ||
        (state.smallCubeTile != 32 && state.smallCubeTile != 64)) {
        SetError(state,
                 "invalid small Cube configuration; legacy Cube and small Cube are exclusive");
        return -1;
    }
    state.keygenSmallCube = smallCube != 0;
    const int inverseCube = BinaryEnvironment("PQC_MLDSA_KEYGEN_CUBE_INVERSE", 0);
    if (inverseCube < 0 || (inverseCube && !smallCube)) {
        SetError(state, "Cube inverse requires the small Cube backend");
        return -1;
    }
    state.keygenCubeInverse = inverseCube != 0;
    const int int8Cube = BinaryEnvironment("PQC_MLDSA_KEYGEN_INT8_CUBE", 0);
    if (int8Cube < 0 || (int8Cube && (!smallCube || !inverseCube))) {
        SetError(state, "INT8 Cube must be 0 or 1 and requires small Cube with Cube inverse");
        return -1;
    }
    state.keygenInt8Cube = int8Cube != 0;
#ifndef PQC_CUBE_INT8_AVAILABLE
    if (state.keygenInt8Cube) {
        SetError(state, "INT8 Cube inverse requested but not compiled");
        return -1;
    }
#endif
    const int fuseMatrix = BinaryEnvironment("PQC_MLDSA_KEYGEN_FUSE_MATRIX", 0);
    if (fuseMatrix < 0 || (fuseMatrix && (!smallCube || !vectorNoise))) {
        SetError(state, "KeyGen fused matrix requires small Cube and vector noise");
        return -1;
    }
    state.keygenFuseMatrix = fuseMatrix != 0;
    const int rowAccum = BinaryEnvironment("PQC_MLDSA_KEYGEN_ROW_ACCUM", 0);
    if (rowAccum < 0 || (rowAccum && (!fuseMatrix || !inverseCube))) {
        SetError(state, "row accumulation requires fused matrix and Cube inverse");
        return -1;
    }
    state.keygenRowAccum = rowAccum != 0;
#ifndef PQC_MLDSA_ROW_MATRIX_AVAILABLE
    if (state.keygenRowAccum) {
        SetError(state, "row accumulation requested but not compiled");
        return -1;
    }
#endif
#ifndef PQC_MLDSA_FUSED_MATRIX_AVAILABLE
    if (state.keygenFuseMatrix) {
        SetError(state, "fused KeyGen matrix requested but not compiled");
        return -1;
    }
#endif
#ifndef PQC_CUBE_SMALL_AVAILABLE
    if (state.keygenSmallCube) {
        SetError(state, "small Cube NTT requested but not compiled");
        return -1;
    }
#endif
    state.cubeGroups = PositiveEnvironment("PQC_MLDSA_CUBE_GROUPS", 32);
    state.cubeTile = PositiveEnvironment("PQC_MLDSA_CUBE_TILE", 32);
    if (state.keygenCapacity < 1 || state.keygenCapacity > kMaximumKeygenBatch || keygenCube < 0 ||
        state.cubeGroups < 1 || state.cubeGroups > 32 ||
        (state.cubeTile != 16 && state.cubeTile != 32)) {
        SetError(state,
                 "invalid KeyGen capacity (1..4096), Cube enable (0/1), groups (1..32), or tile "
                 "(16/32)");
        return -1;
    }
    state.keygenCube = keygenCube != 0;
    state.keygenSha3Cube = NonnegativeEnvironment("PQC_MLDSA_BULK_EXPANDA_CUBE", 0);
    state.sha3Local = BinaryEnvironment("PQC_SHA3_LOCAL", 1);
    state.sha3Pingpong = BinaryEnvironment("PQC_SHA3_PINGPONG", 0);
    if ((state.keygenSha3Cube != 0 && state.keygenSha3Cube != 2 && state.keygenSha3Cube != 3 &&
         state.keygenSha3Cube != 4) ||
        state.sha3Local < 0 || state.sha3Pingpong < 0) {
        SetError(state,
                 "BULK_EXPANDA_CUBE must be 0/2/3/4; SHA3_LOCAL and SHA3_PINGPONG must be 0/1");
        return -1;
    }
#ifndef PQC_SHA3_CUBE_ENABLED
    if (state.keygenSha3Cube) {
        SetError(state, "Cube SHA3 explicitly requested but PQC_BUILD_SHA3_CUBE is disabled");
        return -1;
    }
#endif
#ifndef PQC_ASCEND950_CUBE
    if (state.keygenCube) {
        SetError(state, "Cube KeyGen requires an Ascend950 build");
        return -1;
    }
#endif
    state.keygenShakeStates = KeygenShakeStates();
    state.keygenHashStates =
        KeygenShakeStates("PQC_MLDSA_KEYGEN_HASH_STATES", state.keygenShakeStates);
    if (state.keygenShakeStates < 0 || state.keygenHashStates < 0) {
        SetError(state,
                 "PQC_MLDSA_KEYGEN_SHAKE_STATES/HASH_STATES must be 1, 2, 4, 8, 16, 32, or 64");
        return -1;
    }
#ifndef PQC_ASCEND950_VECTOR_KECCAK
    if (state.keygenShakeStates > 1 || state.keygenHashStates > 1) {
        SetError(state, "vector KeyGen SHAKE requires an Ascend950 build");
        return -1;
    }
#endif

    if (Check(state, aclInit(nullptr), "aclInit") != 0)
        return -1;
    state.initialized = true;
    if (Check(state, aclrtSetDevice(0), "aclrtSetDevice") != 0 ||
        Check(state, aclrtCreateContext(&state.context, 0), "aclrtCreateContext") != 0) {
        Cleanup(state);
        return -1;
    }

    int64_t cubeCores = 0;
    int64_t vectorCores = 0;
    if (Check(state,
              aclrtGetDeviceInfo(0, ACL_DEV_ATTR_CUBE_CORE_NUM, &cubeCores),
              "query Cube core count") != 0 ||
        Check(state,
              aclrtGetDeviceInfo(0, ACL_DEV_ATTR_VECTOR_CORE_NUM, &vectorCores),
              "query Vector core count") != 0 ||
        cubeCores <= 0 || vectorCores < 2 || cubeCores > 1024 || vectorCores > 2048) {
        if (cubeCores <= 0 || vectorCores < 2)
            SetError(state, "device reported no usable MIX core groups");
        Cleanup(state);
        return -1;
    }
    state.coreGroups = static_cast<int>(std::min(cubeCores, vectorCores / 2));
#if defined(PQC_ASCEND_SIM)
    // The C310 op profiler models at most 12 MIX groups reliably for this
    // multi-stage graph.  Hardware builds continue to default to every
    // reported group, and SIM callers may still request a smaller value.
    const int defaultCoreGroups = std::min(state.coreGroups, 12);
#else
    const int defaultCoreGroups = state.coreGroups;
#endif
    const int requestedCoreGroups = PositiveEnvironment("PQC_MLDSA_CORE_GROUPS", defaultCoreGroups);
    if (requestedCoreGroups <= 0 || requestedCoreGroups > state.coreGroups) {
        SetError(state,
                 "PQC_MLDSA_CORE_GROUPS must not exceed the available MIX "
                 "core groups");
        Cleanup(state);
        return -1;
    }
    state.coreGroups = requestedCoreGroups;
    state.capacity = state.coreGroups * 2 * state.lanes;

    if (Check(state,
              aclrtMalloc(&state.rootsDevice,
                          ascend_pqc::kMldsaRootPayloadElements * sizeof(int32_t),
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(ML-DSA roots)") != 0) {
        Cleanup(state);
        return -1;
    }
    if (Check(state,
              aclrtMemcpy(state.rootsDevice,
                          kPrecomputedMldsaRootPayload.size() * sizeof(int32_t),
                          kPrecomputedMldsaRootPayload.data(),
                          kPrecomputedMldsaRootPayload.size() * sizeof(int32_t),
                          ACL_MEMCPY_HOST_TO_DEVICE),
              "copy ML-DSA roots") != 0) {
        Cleanup(state);
        return -1;
    }
    for (ExecutionSlot& slot : state.slots) {
        if (InitializeSlot(state, slot) != 0) {
            Cleanup(state);
            return -1;
        }
    }
    try {
        for (int queueIndex = 0; queueIndex < kQueueCount; ++queueIndex) {
            state.dispatchers[queueIndex] =
                std::thread(DispatchLoop, &state, static_cast<QueueKind>(queueIndex));
        }
    } catch (const std::exception& error) {
        SetError(state, std::string("create ML-DSA dispatcher: ") + error.what());
        Cleanup(state);
        return -1;
    }
    return 0;
}

extern "C" void pqc_mldsa_npu_backend_finalize(void) {
    Cleanup(GetState());
}

extern "C" int pqc_mldsa_npu_batch_metrics(double* us, int* aivs) {
    return GetState().independentBatch.Metrics(us, aivs);
}

/**
 * pqc_mldsa_npu_execute_batch：对外批 API（Sign/Verify）。
 * 组装 PqcMldsaFlowTiling 后交给 independentBatch.Run；KPI 由调用方 Host 墙钟统计。
 */
extern "C" int pqc_mldsa_npu_execute_batch(pqc_mldsa_parameter_t parameter,
                                           pqc_mldsa_batch_operation_t operation,
                                           pqc_mldsa_npu_batch_item_t* items,
                                           size_t count) {
    auto& state = GetState();
    MldsaShape shape{};
    if (!state.initialized || state.stopping || !ResolveMldsaShape(int(parameter), shape))
        return PQC_ERROR_INVALID_ARGUMENT;
    PqcMldsaFlowTiling tiling{0,
                              0,
                              0,
                              0,
                              1,
                              0,
                              0,
                              shape.parameterSet,
                              shape.k,
                              shape.l,
                              shape.eta,
                              shape.tau,
                              shape.gamma1,
                              shape.gamma2,
                              shape.beta,
                              shape.omega,
                              shape.publicKeyBytes,
                              shape.secretKeyBytes,
                              shape.signatureBytes,
                              shape.ctildeBytes,
                              shape.etaPackedBytes,
                              shape.zPackedBytes,
                              shape.w1PackedBytes};
    const int result = state.independentBatch.Run(
        state.context, state.rootsDevice, state.coreGroups * 2, tiling, operation, items, count);
    if (result != PQC_SUCCESS)
        SetError(state, state.independentBatch.Error());
    return result;
}

extern "C" int pqc_mldsa_npu_keygen_from_seed(uint8_t* publicKey,
                                              uint8_t* secretKey,
                                              const uint8_t seed[32],
                                              int parameterSet) {
    State& state = GetState();
    MldsaShape shape{};
    if (publicKey == nullptr || secretKey == nullptr || seed == nullptr ||
        !ResolveMldsaShape(parameterSet, shape)) {
        SetError(state, "invalid ML-DSA KeyGen arguments or parameter set");
        return -1;
    }
    if (!state.initialized || state.stopping) {
        SetError(state, "ML-DSA NPU backend is not accepting KeyGen requests");
        return -1;
    }
    return RunKeygen(state, publicKey, secretKey, seed, shape);
}

extern "C" int pqc_mldsa_npu_keygen_batch_from_seed(uint8_t* publicKeys,
                                                    uint8_t* secretKeys,
                                                    const uint8_t* seeds,
                                                    size_t batch,
                                                    int parameterSet) {
    State& state = GetState();
    MldsaShape shape{};
    if (publicKeys == nullptr || secretKeys == nullptr || seeds == nullptr || batch == 0 ||
        batch > static_cast<size_t>(state.keygenCapacity) ||
        !ResolveMldsaShape(parameterSet, shape)) {
        SetError(state, "invalid ML-DSA batch KeyGen arguments or parameter set");
        return -1;
    }
    if (!state.initialized || state.stopping) {
        SetError(state, "ML-DSA NPU backend is not accepting batch KeyGen requests");
        return -1;
    }
    return RunKeygenBatch(state, publicKeys, secretKeys, seeds, batch, shape);
}

extern "C" int pqc_mldsa_npu_sign_end_to_end(uint8_t* signature,
                                             const uint8_t* message,
                                             size_t messageBytes,
                                             const uint8_t* context,
                                             size_t contextBytes,
                                             const uint8_t randomness[32],
                                             const uint8_t* secretKey,
                                             int parameterSet,
                                             int* attempts) {
    State& state = GetState();
    MldsaShape shape{};
    if (signature == nullptr || message == nullptr || context == nullptr || randomness == nullptr ||
        secretKey == nullptr || !ResolveMldsaShape(parameterSet, shape) || !state.initialized ||
        state.stopping) {
        SetError(state, "invalid or unavailable ML-DSA Sign device flow");
        return -1;
    }
    return RunFlow(state,
                   shape,
                   true,
                   signature,
                   message,
                   messageBytes,
                   context,
                   contextBytes,
                   randomness,
                   secretKey,
                   attempts);
}

extern "C" int pqc_mldsa_npu_verify_end_to_end(const uint8_t* signature,
                                               const uint8_t* message,
                                               size_t messageBytes,
                                               const uint8_t* context,
                                               size_t contextBytes,
                                               const uint8_t* publicKey,
                                               int parameterSet) {
    State& state = GetState();
    MldsaShape shape{};
    if (signature == nullptr || message == nullptr || context == nullptr || publicKey == nullptr ||
        !ResolveMldsaShape(parameterSet, shape) || !state.initialized || state.stopping) {
        SetError(state, "invalid or unavailable ML-DSA Verify device flow");
        return -1;
    }
    return RunFlow(state,
                   shape,
                   false,
                   const_cast<uint8_t*>(signature),
                   message,
                   messageBytes,
                   context,
                   contextBytes,
                   nullptr,
                   publicKey,
                   nullptr);
}

extern "C" int pqc_mldsa_npu_verify_batch44(const uint8_t* signatures,
                                            size_t signatureStride,
                                            const uint8_t* messages,
                                            size_t messageStride,
                                            size_t messageBytes,
                                            const uint8_t* contexts,
                                            size_t contextStride,
                                            size_t contextBytes,
                                            const uint8_t* publicKeys,
                                            size_t publicKeyStride,
                                            int32_t* verifyStatuses,
                                            size_t batch) {
    State& state = GetState();
    if (!state.initialized || state.stopping || signatures == nullptr || messages == nullptr ||
        publicKeys == nullptr || verifyStatuses == nullptr || batch == 0 || batch > 16 ||
        signatureStride < 2420 || messageStride < messageBytes || publicKeyStride < 1312 ||
        contextBytes > 255 ||
        (contextBytes != 0 && (contexts == nullptr || contextStride < contextBytes))) {
        SetError(state, "invalid ML-DSA-44 bulk Verify arguments");
        return -1;
    }

    ExecutionSlot* slot = AcquireSlot(state);
    if (slot == nullptr) {
        SetError(state, "failed to acquire bulk Verify execution slot");
        return -1;
    }

    const size_t messageTotal = std::max<size_t>(1, batch * messageBytes);
    const size_t contextTotal = std::max<size_t>(1, batch * contextBytes);
    const size_t keyTotal = batch * 1312;
    const size_t signatureTotal = batch * 2420;
    const size_t randomnessTotal = batch * 32;
    const size_t workspaceTotal = batch * static_cast<size_t>(ascend_pqc::kMldsaFlowWorkspaceBytes);
    const size_t statusTotal = batch * 512;

    std::vector<uint8_t> packedMessages(messageTotal, 0);
    std::vector<uint8_t> packedContexts(contextTotal, 0);
    std::vector<uint8_t> packedKeys(keyTotal);
    std::vector<uint8_t> packedSignatures(signatureTotal);
    std::vector<int32_t> packedStatuses(statusTotal / sizeof(int32_t), 0);
    for (size_t i = 0; i < batch; ++i) {
        if (messageBytes != 0)
            std::memcpy(packedMessages.data() + i * messageBytes,
                        messages + i * messageStride,
                        messageBytes);
        if (contextBytes != 0)
            std::memcpy(packedContexts.data() + i * contextBytes,
                        contexts + i * contextStride,
                        contextBytes);
        std::memcpy(packedKeys.data() + i * 1312, publicKeys + i * publicKeyStride, 1312);
        std::memcpy(packedSignatures.data() + i * 2420, signatures + i * signatureStride, 2420);
    }
    const bool fixedKey = BinaryEnvironment("PQC_MLDSA_BULK_FIXED_KEY", 0) == 1;
    if (fixedKey) {
        for (size_t i = 1; i < batch; ++i) {
            if (std::memcmp(packedKeys.data(), packedKeys.data() + i * 1312, 1312) != 0) {
                SetError(state, "bulk fixed-key Verify received distinct public keys");
                ReleaseSlot(state, slot);
                return -1;
            }
        }
    }

    void* messageDevice = nullptr;
    void* contextDevice = nullptr;
    void* keyDevice = nullptr;
    void* signatureDevice = nullptr;
    void* randomnessDevice = nullptr;
    void* workspaceDevice = nullptr;
    void* statusDevice = nullptr;
    const auto releaseDevice = [&] {
        if (messageDevice != nullptr)
            (void) aclrtFree(messageDevice);
        if (contextDevice != nullptr)
            (void) aclrtFree(contextDevice);
        if (keyDevice != nullptr)
            (void) aclrtFree(keyDevice);
        if (signatureDevice != nullptr)
            (void) aclrtFree(signatureDevice);
        if (randomnessDevice != nullptr)
            (void) aclrtFree(randomnessDevice);
        if (workspaceDevice != nullptr)
            (void) aclrtFree(workspaceDevice);
        if (statusDevice != nullptr)
            (void) aclrtFree(statusDevice);
    };

    int status =
        Check(state, aclrtSetCurrentContext(state.context), "aclrtSetCurrentContext(bulk Verify)");
    if (status == 0 &&
        (Check(state,
               aclrtMalloc(&messageDevice, messageTotal, ACL_MEM_MALLOC_HUGE_FIRST),
               "aclrtMalloc(bulk Verify message)") != 0 ||
         Check(state,
               aclrtMalloc(&contextDevice, contextTotal, ACL_MEM_MALLOC_HUGE_FIRST),
               "aclrtMalloc(bulk Verify context)") != 0 ||
         Check(state,
               aclrtMalloc(&keyDevice, keyTotal, ACL_MEM_MALLOC_HUGE_FIRST),
               "aclrtMalloc(bulk Verify key)") != 0 ||
         Check(state,
               aclrtMalloc(&signatureDevice, signatureTotal, ACL_MEM_MALLOC_HUGE_FIRST),
               "aclrtMalloc(bulk Verify signature)") != 0 ||
         Check(state,
               aclrtMalloc(&randomnessDevice, randomnessTotal, ACL_MEM_MALLOC_HUGE_FIRST),
               "aclrtMalloc(bulk Verify randomness)") != 0 ||
         Check(state,
               aclrtMalloc(&workspaceDevice, workspaceTotal, ACL_MEM_MALLOC_HUGE_FIRST),
               "aclrtMalloc(bulk Verify workspace)") != 0 ||
         Check(state,
               aclrtMalloc(&statusDevice, statusTotal, ACL_MEM_MALLOC_HUGE_FIRST),
               "aclrtMalloc(bulk Verify status)") != 0))
        status = -1;

    if (status == 0 &&
        (Check(state,
               CopyMemory(messageDevice,
                          messageTotal,
                          packedMessages.data(),
                          messageTotal,
                          ACL_MEMCPY_HOST_TO_DEVICE,
                          slot->stream),
               "copy bulk Verify messages") != 0 ||
         Check(state,
               CopyMemory(contextDevice,
                          contextTotal,
                          packedContexts.data(),
                          contextTotal,
                          ACL_MEMCPY_HOST_TO_DEVICE,
                          slot->stream),
               "copy bulk Verify contexts") != 0 ||
         Check(state,
               CopyMemory(keyDevice,
                          keyTotal,
                          packedKeys.data(),
                          keyTotal,
                          ACL_MEMCPY_HOST_TO_DEVICE,
                          slot->stream),
               "copy bulk Verify public keys") != 0 ||
         Check(state,
               CopyMemory(signatureDevice,
                          signatureTotal,
                          packedSignatures.data(),
                          signatureTotal,
                          ACL_MEMCPY_HOST_TO_DEVICE,
                          slot->stream),
               "copy bulk Verify signatures") != 0 ||
         Check(state,
               aclrtMemsetAsync(workspaceDevice, workspaceTotal, 0, workspaceTotal, slot->stream),
               "clear bulk Verify workspace") != 0 ||
         Check(state,
               aclrtMemsetAsync(statusDevice, statusTotal, 0, statusTotal, slot->stream),
               "clear bulk Verify status") != 0))
        status = -1;

    PqcMldsaFlowTiling tiling{static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::VerifyBatch44),
                              static_cast<int32_t>(messageBytes),
                              static_cast<int32_t>(contextBytes),
                              0,
                              static_cast<int32_t>(batch),
                              0,
                              0,
                              44,
                              4,
                              4,
                              2,
                              39,
                              1 << 17,
                              (kQ - 1) / 88,
                              78,
                              80,
                              1312,
                              2560,
                              2420,
                              32,
                              96,
                              576,
                              192};
    if (status == 0) {
        PqcMldsaFlowTiling expandTiling{
            static_cast<int32_t>(ascend_pqc::MldsaFlowOperation::ExpandMatrix),
            static_cast<int32_t>(messageBytes),
            static_cast<int32_t>(contextBytes),
            0,
            16,
            0,
            0,
            44,
            4,
            4,
            2,
            39,
            1 << 17,
            (kQ - 1) / 88,
            78,
            80,
            1312,
            2560,
            2420,
            32,
            96,
            576,
            192};
        const size_t expandRequests = fixedKey ? 1 : batch;
        for (size_t request = 0; request < expandRequests && status == 0; ++request) {
            ACLRT_LAUNCH_KERNEL(mldsa_flow_expand_matrix44)
            (16,
             slot->stream,
             static_cast<uint8_t*>(messageDevice) + request * messageBytes,
             static_cast<uint8_t*>(contextDevice) + request * contextBytes,
             static_cast<uint8_t*>(keyDevice) + request * 1312,
             static_cast<uint8_t*>(signatureDevice) + request * 2420,
             static_cast<uint8_t*>(randomnessDevice) + request * 32,
             static_cast<uint8_t*>(workspaceDevice) +
                 request * ascend_pqc::kMldsaFlowWorkspaceBytes,
             state.rootsDevice,
             static_cast<uint8_t*>(statusDevice) + request * 512,
             &expandTiling);
#if defined(PQC_ASCEND_SIM)
            if (Check(state,
                      aclrtSynchronizeStream(slot->stream),
                      "bulk Verify matrix stage synchronize") != 0)
                status = -1;
#endif
        }
        constexpr size_t matrixBytes = 16U * 256U * sizeof(int32_t);
        for (size_t request = 1; fixedKey && request < batch && status == 0; ++request) {
            if (Check(state,
                      CopyMemory(static_cast<uint8_t*>(workspaceDevice) +
                                     request * ascend_pqc::kMldsaFlowWorkspaceBytes,
                                 matrixBytes,
                                 workspaceDevice,
                                 matrixBytes,
                                 ACL_MEMCPY_DEVICE_TO_DEVICE,
                                 slot->stream),
                      "copy cached bulk Verify matrix") != 0)
                status = -1;
        }
    }
    if (status == 0) {
        ACLRT_LAUNCH_KERNEL(mldsa_flow_verify_batch44)
        (static_cast<uint32_t>(batch),
         slot->stream,
         messageDevice,
         contextDevice,
         keyDevice,
         signatureDevice,
         randomnessDevice,
         workspaceDevice,
         state.rootsDevice,
         statusDevice,
         &tiling);
        if (Check(state, aclrtSynchronizeStream(slot->stream), "bulk Verify kernel synchronize") !=
            0)
            status = -1;
    }
    if (status == 0 && Check(state,
                             CopyMemory(packedStatuses.data(),
                                        statusTotal,
                                        statusDevice,
                                        statusTotal,
                                        ACL_MEMCPY_DEVICE_TO_HOST,
                                        slot->stream),
                             "copy bulk Verify statuses") != 0)
        status = -1;
    if (status == 0) {
        for (size_t i = 0; i < batch; ++i)
            verifyStatuses[i] = packedStatuses[i * 128];
        state.polynomials += static_cast<uint64_t>(batch);
        ++state.batches;
        ++state.fusedLaunches;
        uint64_t observed = state.maximumBatch.load(std::memory_order_relaxed);
        const uint64_t active = static_cast<uint64_t>(batch);
        while (observed < active && !state.maximumBatch.compare_exchange_weak(
                                        observed, active, std::memory_order_relaxed)) {
        }
    }
    releaseDevice();
    ReleaseSlot(state, slot);
    return status;
}

extern "C" int pqc_mldsa_npu_keygen_debug_workspace(int32_t* workspace,
                                                    size_t workspaceElements,
                                                    const uint8_t seed[32],
                                                    int parameterSet) {
    State& state = GetState();
    MldsaShape shape{};
    if (workspace == nullptr || workspaceElements == 0 || seed == nullptr ||
        !ResolveMldsaShape(parameterSet, shape)) {
        SetError(state, "invalid ML-DSA KeyGen debug arguments");
        return -1;
    }
    if (!state.initialized || state.stopping) {
        SetError(state, "ML-DSA NPU backend is not accepting KeyGen debug requests");
        return -1;
    }
    std::vector<uint8_t> publicKey(static_cast<size_t>(shape.publicKeyBytes));
    std::vector<uint8_t> secretKey(static_cast<size_t>(shape.secretKeyBytes));
    return RunKeygen(
        state, publicKey.data(), secretKey.data(), seed, shape, workspace, workspaceElements);
}

extern "C" int pqc_mldsa_npu_keygen_debug_batch_workspace(int32_t* workspace,
                                                          size_t workspaceElements,
                                                          const uint8_t* seeds,
                                                          size_t batch,
                                                          int parameterSet) {
    State& state = GetState();
    MldsaShape shape{};
    if (workspace == nullptr || seeds == nullptr || batch == 0 ||
        batch > static_cast<size_t>(state.keygenCapacity) ||
        !ResolveMldsaShape(parameterSet, shape) || !state.initialized || state.stopping) {
        SetError(state, "invalid batch KeyGen debug arguments or backend state");
        return -1;
    }
    std::vector<uint8_t> publicKeys(batch * shape.publicKeyBytes);
    std::vector<uint8_t> secretKeys(batch * shape.secretKeyBytes);
    return RunKeygenBatch(state,
                          publicKeys.data(),
                          secretKeys.data(),
                          seeds,
                          batch,
                          shape,
                          workspace,
                          workspaceElements,
                          PositiveEnvironment("PQC_MLDSA_KEYGEN_STAGE_COUNT", 7));
}

extern "C" int pqc_mldsa_npu_keygen_debug_outputs(uint8_t* publicKey,
                                                  uint8_t* secretKey,
                                                  int32_t* workspace,
                                                  size_t workspaceElements,
                                                  const uint8_t seed[32],
                                                  int parameterSet,
                                                  int startStage) {
    State& state = GetState();
    MldsaShape shape{};
    if (publicKey == nullptr || secretKey == nullptr || seed == nullptr ||
        !ResolveMldsaShape(parameterSet, shape) ||
        (workspace == nullptr && workspaceElements != 0) || startStage < 0 || startStage > 6) {
        SetError(state, "invalid ML-DSA KeyGen debug-output arguments");
        return -1;
    }
    if (!state.initialized || state.stopping) {
        SetError(state, "ML-DSA NPU backend is not accepting KeyGen debug requests");
        return -1;
    }
    return RunKeygen(
        state, publicKey, secretKey, seed, shape, workspace, workspaceElements, startStage);
}

extern "C" int pqc_mldsa_npu_transform(int32_t coefficients[256], int inverse) {
    if (coefficients == nullptr)
        return -1;
    Request request{coefficients, coefficients, nullptr, 1};
    return Submit(GetState(), inverse ? QueueKind::Intt : QueueKind::Ntt, request);
}

extern "C" int
pqc_mldsa_npu_transform_batch(int32_t* coefficients, int polynomialCount, int inverse) {
    if (coefficients == nullptr || polynomialCount <= 0 || polynomialCount > 8)
        return -1;
    std::array<Request, 8> requests{};
    for (int i = 0; i < polynomialCount; ++i) {
        int32_t* polynomial = coefficients + static_cast<size_t>(i) * kDegree;
        requests[i].output = polynomial;
        requests[i].lhs = polynomial;
    }
    return SubmitMany(
        GetState(), inverse ? QueueKind::Intt : QueueKind::Ntt, requests.data(), polynomialCount);
}

extern "C" int pqc_mldsa_npu_pointwise(int32_t lhs[256], const int32_t rhs[256]) {
    if (lhs == nullptr || rhs == nullptr)
        return -1;
    Request request{lhs, lhs, rhs, 1};
    return Submit(GetState(), QueueKind::Pointwise, request);
}

extern "C" int pqc_mldsa_npu_pointwise_intt(int32_t lhs[256], const int32_t rhs[256]) {
    if (lhs == nullptr || rhs == nullptr)
        return -1;
    Request request{lhs, lhs, rhs, 1};
    return Submit(GetState(), QueueKind::PointwiseIntt, request);
}

extern "C" int pqc_mldsa_npu_pointwise_acc(int32_t result[256],
                                           const int32_t* lhs,
                                           const int32_t* rhs,
                                           int vectorLength) {
    if (result == nullptr || lhs == nullptr || rhs == nullptr ||
        (vectorLength != 4 && vectorLength != 5 && vectorLength != 7))
        return -1;
    const QueueKind kind = vectorLength == 4   ? QueueKind::Acc4
                           : vectorLength == 5 ? QueueKind::Acc5
                                               : QueueKind::Acc7;
    Request request{result, lhs, rhs, vectorLength};
    return Submit(GetState(), kind, request);
}

extern "C" int pqc_mldsa_npu_pointwise_acc_intt(int32_t result[256],
                                                const int32_t* lhs,
                                                const int32_t* rhs,
                                                int vectorLength) {
    if (result == nullptr || lhs == nullptr || rhs == nullptr ||
        (vectorLength != 4 && vectorLength != 5 && vectorLength != 7))
        return -1;
    const QueueKind kind = vectorLength == 4   ? QueueKind::AccIntt4
                           : vectorLength == 5 ? QueueKind::AccIntt5
                                               : QueueKind::AccIntt7;
    Request request{result, lhs, rhs, vectorLength};
    return Submit(GetState(), kind, request);
}

extern "C" int pqc_mldsa_npu_matrix_pointwise_acc_intt(int32_t* results,
                                                       const int32_t* matrix,
                                                       const int32_t* vector,
                                                       int rowCount,
                                                       int vectorLength) {
    if (results == nullptr || matrix == nullptr || vector == nullptr || rowCount <= 0 ||
        rowCount > 8 || (vectorLength != 4 && vectorLength != 5 && vectorLength != 7))
        return -1;
    const QueueKind kind = vectorLength == 4   ? QueueKind::AccIntt4
                           : vectorLength == 5 ? QueueKind::AccIntt5
                                               : QueueKind::AccIntt7;
    std::array<Request, 8> requests{};
    const size_t rowElements = static_cast<size_t>(vectorLength) * kDegree;
    for (int row = 0; row < rowCount; ++row) {
        requests[row].output = results + static_cast<size_t>(row) * kDegree;
        requests[row].lhs = matrix + static_cast<size_t>(row) * rowElements;
        requests[row].rhs = vector;
        requests[row].vectorLength = vectorLength;
        // C310/Ascend950 SIM is byte-exact for a multi-row request-lane wave,
        // while launching the same coefficient-SIMD kernel with several
        // blocks corrupts row zero.  Keep the fast Gather path for individual
        // polynomials and explicitly select the independently verified lane
        // layout for a matrix-row group.
        requests[row].forceLaneSimd = true;
    }
    return SubmitMany(GetState(), kind, requests.data(), rowCount);
}

extern "C" int pqc_mldsa_npu_verify_row_l4(int32_t result[256],
                                           const int32_t* matrixRow,
                                           const int32_t* zHat,
                                           const int32_t shiftedT1Hat[256],
                                           const int32_t challengeHat[256]) {
    if (result == nullptr || matrixRow == nullptr || zHat == nullptr || shiftedT1Hat == nullptr ||
        challengeHat == nullptr)
        return -1;
    std::array<int32_t, 5 * kDegree> lhs{};
    std::array<int32_t, 5 * kDegree> rhs{};
    std::copy_n(matrixRow, 4 * kDegree, lhs.data());
    std::copy_n(zHat, 4 * kDegree, rhs.data());
    for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
        lhs[4 * kDegree + coefficient] =
            Canonical(-static_cast<int64_t>(shiftedT1Hat[coefficient]));
        rhs[4 * kDegree + coefficient] = challengeHat[coefficient];
    }
    Request request{result, lhs.data(), rhs.data(), 5};
    return Submit(GetState(), QueueKind::Acc5, request);
}

extern "C" int pqc_mldsa_npu_reject(int32_t* z,
                                    int32_t* w0,
                                    const int32_t challenge[256],
                                    const int32_t* s1,
                                    const int32_t* s2,
                                    const int32_t* t0,
                                    const int32_t* y,
                                    int k,
                                    int l,
                                    int tau,
                                    int gamma1,
                                    int gamma2,
                                    int beta,
                                    int* rejectStage) {
    if (z == nullptr || w0 == nullptr || challenge == nullptr || s1 == nullptr || s2 == nullptr ||
        t0 == nullptr || y == nullptr || rejectStage == nullptr)
        return -1;

    QueueKind kind;
    if (k == 4 && l == 4 && tau == 39 && gamma1 == (1 << 17) && gamma2 == (kQ - 1) / 88 &&
        beta == 78) {
        kind = QueueKind::Reject44;
    } else if (k == 6 && l == 5 && tau == 49 && gamma1 == (1 << 19) && gamma2 == (kQ - 1) / 32 &&
               beta == 196) {
        kind = QueueKind::Reject65;
    } else if (k == 8 && l == 7 && tau == 60 && gamma1 == (1 << 19) && gamma2 == (kQ - 1) / 32 &&
               beta == 120) {
        kind = QueueKind::Reject87;
    } else {
        SetError(GetState(), "unsupported ML-DSA reject parameter set");
        return -1;
    }

    Request request{};
    request.zOutput = z;
    request.w0Output = w0;
    request.challenge = challenge;
    request.s1 = s1;
    request.s2 = s2;
    request.t0 = t0;
    request.y = y;
    request.w0 = w0;
    request.rejectStage = rejectStage;
    request.k = k;
    request.l = l;
    request.tau = tau;
    request.gamma1 = gamma1;
    request.gamma2 = gamma2;
    request.beta = beta;
    return Submit(GetState(), kind, request);
}

extern "C" int pqc_mldsa_npu_backend_capacity(void) {
    return GetState().capacity;
}

extern "C" int pqc_mldsa_npu_backend_statistics(uint64_t* nttLaunches,
                                                uint64_t* inttLaunches,
                                                uint64_t* pointwiseLaunches,
                                                uint64_t* pointwiseAccLaunches,
                                                uint64_t* fusedLaunches,
                                                uint64_t* polynomials,
                                                uint64_t* paddedPolynomials,
                                                uint64_t* batches,
                                                uint64_t* fullBatches,
                                                uint64_t* maximumBatch,
                                                uint64_t* rejectLaunches,
                                                uint64_t* rejectCandidates,
                                                uint64_t* rejectS2,
                                                uint64_t* rejectZ,
                                                uint64_t* rejectT0,
                                                uint64_t* keygenLaunches,
                                                uint64_t* keygenShakeStreams) {
    if (nttLaunches == nullptr || inttLaunches == nullptr || pointwiseLaunches == nullptr ||
        pointwiseAccLaunches == nullptr || fusedLaunches == nullptr || polynomials == nullptr ||
        paddedPolynomials == nullptr || batches == nullptr || fullBatches == nullptr ||
        maximumBatch == nullptr || rejectLaunches == nullptr || rejectCandidates == nullptr ||
        rejectS2 == nullptr || rejectZ == nullptr || rejectT0 == nullptr ||
        keygenLaunches == nullptr || keygenShakeStreams == nullptr)
        return -1;
    State& state = GetState();
    *nttLaunches = state.nttLaunches.load();
    *inttLaunches = state.inttLaunches.load();
    *pointwiseLaunches = state.pointwiseLaunches.load();
    *pointwiseAccLaunches = state.pointwiseAccLaunches.load();
    *fusedLaunches = state.fusedLaunches.load();
    *polynomials = state.polynomials.load();
    *paddedPolynomials = state.paddedPolynomials.load();
    *batches = state.batches.load();
    *fullBatches = state.fullBatches.load();
    *maximumBatch = state.maximumBatch.load();
    *rejectLaunches = state.rejectLaunches.load();
    *rejectCandidates = state.rejectCandidates.load();
    *rejectS2 = state.rejectS2.load();
    *rejectZ = state.rejectZ.load();
    *rejectT0 = state.rejectT0.load();
    *keygenLaunches = state.keygenLaunches.load();
    *keygenShakeStreams = state.keygenShakeStreams.load();
    return 0;
}

extern "C" const char* pqc_mldsa_npu_backend_last_error(void) {
    return GetState().error.c_str();
}
