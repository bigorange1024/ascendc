#include "mlkem_backend_runtime.h"
#include "pqc/tiling.hpp"

#include <acl/acl.h>
#include <array>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>

#include "aclrtlaunch_mlkem_poly.h"
#include "aclrtlaunch_mlkem_polyvec.h"

namespace {

constexpr int kBatch = 64;
constexpr int kLanesPerAiv = 32;
constexpr int kDegree = 256;
constexpr int kMaxVectorLength = 4;
constexpr size_t kElements = static_cast<size_t>(kBatch) * kDegree;
constexpr size_t kBytes = kElements * sizeof(int32_t);
constexpr size_t kVectorElements = kMaxVectorLength * kElements;
constexpr size_t kVectorBytes = kVectorElements * sizeof(int32_t);

struct MulRequest {
    int16_t *result;
    const int16_t *lhs;
    const int16_t *rhs;
};

struct State {
    bool initialized = false;
    aclrtStream stream = nullptr;
    void *inputDevice = nullptr;
    void *unusedRhsDevice = nullptr;
    void *outputDevice = nullptr;
    void *rootsDevice = nullptr;
    void *expandedRootsDevice = nullptr;
    int32_t *inputHost = nullptr;
    int32_t *rhsHost = nullptr;
    int32_t *outputHost = nullptr;
    PqcPolyTiling *tiling = nullptr;
    PqcPolyvecTiling *polyvecTiling = nullptr;
    uint64_t nttLaunches = 0;
    uint64_t inttLaunches = 0;
    uint64_t basemulLaunches = 0;
    std::mutex batchMutex;
    std::condition_variable batchCondition;
    std::array<int16_t *, kBatch> requests{};
    uint64_t batchGeneration = 0;
    int batchArrivals = 0;
    int batchInverse = -1;
    bool batchFailed = false;
    std::mutex mulMutex;
    std::condition_variable mulCondition;
    std::array<MulRequest, kBatch> mulRequests{};
    uint64_t mulGeneration = 0;
    int mulArrivals = 0;
    int mulVectorLength = 0;
    bool mulFailed = false;
    std::string error;
};

thread_local int threadSlot = -1;

State &GetState()
{
    static State state;
    return state;
}

int Fail(State &state, const char *operation, aclError error)
{
    state.error = std::string(operation) + ": aclError=" +
                  std::to_string(static_cast<int>(error));
    return -1;
}

int Check(State &state, aclError error, const char *operation)
{
    return error == ACL_ERROR_NONE ? 0 : Fail(state, operation, error);
}

uint32_t ReverseSevenBits(uint32_t value)
{
    uint32_t result = 0;
    for (int bit = 0; bit < 7; ++bit) {
        result = (result << 1) | ((value >> bit) & 1U);
    }
    return result;
}

int32_t ModularPower(int32_t base, uint32_t exponent)
{
    constexpr int32_t q = 3329;
    int64_t result = 1;
    int64_t factor = base;
    while (exponent != 0) {
        if ((exponent & 1U) != 0) result = (result * factor) % q;
        factor = (factor * factor) % q;
        exponent >>= 1;
    }
    return static_cast<int32_t>(result);
}

std::array<int32_t, 128> BuildRoots()
{
    constexpr int32_t q = 3329;
    constexpr int32_t montgomeryR = 65536 % q;
    std::array<int32_t, 128> roots{};
    for (uint32_t i = 0; i < roots.size(); ++i) {
        int32_t value =
            (ModularPower(17, ReverseSevenBits(i)) * montgomeryR) % q;
        if (value > q / 2) value -= q;
        roots[i] = value;
    }
    return roots;
}

void Cleanup(State &state)
{
    if (state.inputHost != nullptr) {
        (void)aclrtFreeHost(state.inputHost);
        state.inputHost = nullptr;
    }
    if (state.rhsHost != nullptr) {
        (void)aclrtFreeHost(state.rhsHost);
        state.rhsHost = nullptr;
    }
    if (state.outputHost != nullptr) {
        (void)aclrtFreeHost(state.outputHost);
        state.outputHost = nullptr;
    }
    if (state.polyvecTiling != nullptr) {
        (void)aclrtFreeHost(state.polyvecTiling);
        state.polyvecTiling = nullptr;
    }
    if (state.tiling != nullptr) {
        (void)aclrtFreeHost(state.tiling);
        state.tiling = nullptr;
    }
    if (state.inputDevice != nullptr) {
        (void)aclrtFree(state.inputDevice);
        state.inputDevice = nullptr;
    }
    if (state.unusedRhsDevice != nullptr) {
        (void)aclrtFree(state.unusedRhsDevice);
        state.unusedRhsDevice = nullptr;
    }
    if (state.outputDevice != nullptr) {
        (void)aclrtFree(state.outputDevice);
        state.outputDevice = nullptr;
    }
    if (state.rootsDevice != nullptr) {
        (void)aclrtFree(state.rootsDevice);
        state.rootsDevice = nullptr;
    }
    if (state.expandedRootsDevice != nullptr) {
        (void)aclrtFree(state.expandedRootsDevice);
        state.expandedRootsDevice = nullptr;
    }
    if (state.stream != nullptr) {
        (void)aclrtDestroyStream(state.stream);
        state.stream = nullptr;
    }
    if (state.initialized) {
        (void)aclrtResetDevice(0);
        (void)aclFinalize();
        state.initialized = false;
    }
}

int RunTransform(State &state,
                 const std::array<int16_t *, kBatch> &requests, int inverse)
{
    for (int slot = 0; slot < kBatch; ++slot) {
        const int aiv = slot / kLanesPerAiv;
        const int lane = slot % kLanesPerAiv;
        for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
            const size_t offset =
                (static_cast<size_t>(aiv) * kDegree + coefficient) *
                    kLanesPerAiv +
                lane;
            state.inputHost[offset] = requests[slot][coefficient];
        }
    }

    if (Check(state,
              aclrtMemcpy(state.inputDevice, kVectorBytes, state.inputHost,
                          kBytes,
                          ACL_MEMCPY_HOST_TO_DEVICE),
              "copy transform input") != 0)
        return -1;

    state.tiling->op =
        inverse ? static_cast<int32_t>(ascend_pqc::PolyOp::InverseNtt)
                : static_cast<int32_t>(ascend_pqc::PolyOp::ForwardNtt);
    ACLRT_LAUNCH_KERNEL(mlkem_poly)(
        1, state.stream, state.inputDevice, state.unusedRhsDevice,
        state.outputDevice, state.rootsDevice, state.tiling);
    if (Check(state, aclrtSynchronizeStream(state.stream),
              "transform synchronize") != 0)
        return -1;
    if (Check(state,
              aclrtMemcpy(state.outputHost, kBytes, state.outputDevice,
                          kBytes, ACL_MEMCPY_DEVICE_TO_HOST),
              "copy transform output") != 0)
        return -1;

    for (int slot = 0; slot < kBatch; ++slot) {
        const int aiv = slot / kLanesPerAiv;
        const int lane = slot % kLanesPerAiv;
        for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
            const size_t offset =
                (static_cast<size_t>(aiv) * kDegree + coefficient) *
                    kLanesPerAiv +
                lane;
            requests[slot][coefficient] =
                static_cast<int16_t>(state.outputHost[offset]);
        }
    }
    if (inverse)
        ++state.inttLaunches;
    else
        ++state.nttLaunches;
    return 0;
}

int RunBaseMul(State &state,
               const std::array<MulRequest, kBatch> &requests,
               int vectorLength)
{
    for (int component = 0; component < vectorLength; ++component) {
        for (int slot = 0; slot < kBatch; ++slot) {
            const int aiv = slot / kLanesPerAiv;
            const int lane = slot % kLanesPerAiv;
            const int16_t *lhs = requests[slot].lhs + component * kDegree;
            const int16_t *rhs = requests[slot].rhs + component * kDegree;
            for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
                const int plane = coefficient & 3;
                const int ring = coefficient >> 2;
                const size_t offset =
                    static_cast<size_t>(component) * kElements +
                    ((static_cast<size_t>(aiv) * 4 + plane) * 64 + ring) *
                        kLanesPerAiv +
                    lane;
                state.inputHost[offset] = lhs[coefficient];
                state.rhsHost[offset] = rhs[coefficient];
            }
        }
    }

    const size_t vectorBytes = static_cast<size_t>(vectorLength) * kBytes;
    if (Check(state,
              aclrtMemcpy(state.inputDevice, kVectorBytes, state.inputHost,
                          vectorBytes, ACL_MEMCPY_HOST_TO_DEVICE),
              "copy polyvec lhs") != 0 ||
        Check(state,
              aclrtMemcpy(state.unusedRhsDevice, kVectorBytes,
                          state.rhsHost, vectorBytes,
                          ACL_MEMCPY_HOST_TO_DEVICE),
              "copy polyvec rhs") != 0)
        return -1;

    *state.polyvecTiling = {kBatch, kLanesPerAiv, vectorLength, 1, 1, 0};
    ACLRT_LAUNCH_KERNEL(mlkem_polyvec)(
        1, state.stream, state.inputDevice, state.unusedRhsDevice,
        state.outputDevice, state.expandedRootsDevice, state.polyvecTiling);
    if (Check(state, aclrtSynchronizeStream(state.stream),
              "polyvec synchronize") != 0 ||
        Check(state,
              aclrtMemcpy(state.outputHost, kBytes, state.outputDevice,
                          kBytes, ACL_MEMCPY_DEVICE_TO_HOST),
              "copy polyvec output") != 0)
        return -1;
    ++state.basemulLaunches;

    for (int slot = 0; slot < kBatch; ++slot) {
        const int aiv = slot / kLanesPerAiv;
        const int lane = slot % kLanesPerAiv;
        for (int coefficient = 0; coefficient < kDegree; ++coefficient) {
            const int plane = coefficient & 3;
            const int ring = coefficient >> 2;
            const size_t offset =
                ((static_cast<size_t>(aiv) * 4 + plane) * 64 + ring) *
                    kLanesPerAiv +
                lane;
            requests[slot].result[coefficient] =
                static_cast<int16_t>(state.outputHost[offset]);
        }
    }
    return 0;
}

} // namespace

extern "C" int pqc_mlkem_npu_backend_initialize(void)
{
    State &state = GetState();
    if (state.initialized) return 0;
    state.error.clear();
    state.nttLaunches = 0;
    state.inttLaunches = 0;
    state.basemulLaunches = 0;
    state.batchGeneration = 0;
    state.batchArrivals = 0;
    state.batchInverse = -1;
    state.batchFailed = false;
    state.mulGeneration = 0;
    state.mulArrivals = 0;
    state.mulVectorLength = 0;
    state.mulFailed = false;

    if (Check(state, aclInit(nullptr), "aclInit") != 0) return -1;
    state.initialized = true;
    if (Check(state, aclrtSetDevice(0), "aclrtSetDevice") != 0) {
        Cleanup(state);
        return -1;
    }
    if (Check(state, aclrtCreateStream(&state.stream), "aclrtCreateStream") !=
            0 ||
        Check(state,
              aclrtMalloc(&state.inputDevice, kVectorBytes,
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(input)") != 0 ||
        Check(state,
              aclrtMalloc(&state.unusedRhsDevice, kVectorBytes,
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(rhs)") != 0 ||
        Check(state,
              aclrtMalloc(&state.outputDevice, kBytes,
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(output)") != 0 ||
        Check(state,
              aclrtMalloc(&state.rootsDevice, 128 * sizeof(int32_t),
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(roots)") != 0 ||
        Check(state,
              aclrtMalloc(&state.expandedRootsDevice,
                          64 * kLanesPerAiv * sizeof(int32_t),
                          ACL_MEM_MALLOC_HUGE_FIRST),
              "aclrtMalloc(expanded roots)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void **>(&state.tiling),
                              sizeof(*state.tiling)),
              "aclrtMallocHost(tiling)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void **>(&state.polyvecTiling),
                              sizeof(*state.polyvecTiling)),
              "aclrtMallocHost(polyvec tiling)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void **>(&state.inputHost),
                              kVectorBytes),
              "aclrtMallocHost(input)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void **>(&state.rhsHost),
                              kVectorBytes),
              "aclrtMallocHost(rhs)") != 0 ||
        Check(state,
              aclrtMallocHost(reinterpret_cast<void **>(&state.outputHost),
                              kBytes),
              "aclrtMallocHost(output)") != 0) {
        Cleanup(state);
        return -1;
    }

    const auto roots = BuildRoots();
    std::array<int32_t, 64 * kLanesPerAiv> expandedRoots{};
    for (int ring = 0; ring < 64; ++ring) {
        for (int lane = 0; lane < kLanesPerAiv; ++lane)
            expandedRoots[ring * kLanesPerAiv + lane] = roots[64 + ring];
    }
    if (Check(state,
              aclrtMemcpy(state.rootsDevice, roots.size() * sizeof(int32_t),
                          roots.data(), roots.size() * sizeof(int32_t),
                          ACL_MEMCPY_HOST_TO_DEVICE),
              "copy roots") != 0) {
        Cleanup(state);
        return -1;
    }
    if (Check(state,
              aclrtMemcpy(state.expandedRootsDevice,
                          expandedRoots.size() * sizeof(int32_t),
                          expandedRoots.data(),
                          expandedRoots.size() * sizeof(int32_t),
                          ACL_MEMCPY_HOST_TO_DEVICE),
              "copy expanded roots") != 0) {
        Cleanup(state);
        return -1;
    }
    *state.tiling = {kBatch, kLanesPerAiv, 1, 1, 0};
    return 0;
}

extern "C" void pqc_mlkem_npu_backend_finalize(void)
{
    Cleanup(GetState());
}

extern "C" int pqc_mlkem_npu_backend_set_thread_slot(int slot)
{
    if (slot < -1 || slot >= kBatch) return -1;
    threadSlot = slot;
    return 0;
}

extern "C" int pqc_mlkem_npu_transform(int16_t coefficients[256], int inverse)
{
    State &state = GetState();
    if (!state.initialized || coefficients == nullptr) {
        state.error = "NPU backend is not initialized";
        return -1;
    }

    if (threadSlot < 0) {
        state.error = "NPU transform requires a configured batch thread slot";
        return -1;
    }

    std::unique_lock<std::mutex> lock(state.batchMutex);
    if (state.batchFailed) return -1;
    const uint64_t generation = state.batchGeneration;
    if (state.batchArrivals == 0) {
        state.batchInverse = inverse;
    } else if (state.batchInverse != inverse) {
        state.error = "batched native-hook sequence diverged";
        state.batchFailed = true;
        ++state.batchGeneration;
        state.batchArrivals = 0;
        lock.unlock();
        state.batchCondition.notify_all();
        return -1;
    }
    state.requests[threadSlot] = coefficients;
    ++state.batchArrivals;

    if (state.batchArrivals == kBatch) {
        const auto requests = state.requests;
        lock.unlock();
        const int result = RunTransform(state, requests, inverse);
        lock.lock();
        if (result != 0) state.batchFailed = true;
        state.batchArrivals = 0;
        state.batchInverse = -1;
        ++state.batchGeneration;
        lock.unlock();
        state.batchCondition.notify_all();
        return result;
    }

    state.batchCondition.wait(lock, [&state, generation] {
        return state.batchGeneration != generation || state.batchFailed;
    });
    return state.batchFailed ? -1 : 0;
}

extern "C" int pqc_mlkem_npu_basemul_acc(int16_t result[256],
                                           const int16_t *lhs,
                                           const int16_t *rhs,
                                           int vectorLength)
{
    State &state = GetState();
    if (!state.initialized || result == nullptr || lhs == nullptr ||
        rhs == nullptr || vectorLength < 2 || vectorLength > 4) {
        state.error = "invalid NPU basemul request";
        return -1;
    }
    const MulRequest request{result, lhs, rhs};
    if (threadSlot < 0) {
        state.error = "NPU basemul requires a configured batch thread slot";
        return -1;
    }

    std::unique_lock<std::mutex> lock(state.mulMutex);
    if (state.mulFailed) return -1;
    const uint64_t generation = state.mulGeneration;
    if (state.mulArrivals == 0) {
        state.mulVectorLength = vectorLength;
    } else if (state.mulVectorLength != vectorLength) {
        state.error = "batched basemul parameter sets diverged";
        state.mulFailed = true;
        ++state.mulGeneration;
        state.mulArrivals = 0;
        lock.unlock();
        state.mulCondition.notify_all();
        return -1;
    }
    state.mulRequests[threadSlot] = request;
    ++state.mulArrivals;

    if (state.mulArrivals == kBatch) {
        const auto requests = state.mulRequests;
        lock.unlock();
        const int status = RunBaseMul(state, requests, vectorLength);
        lock.lock();
        if (status != 0) state.mulFailed = true;
        state.mulArrivals = 0;
        state.mulVectorLength = 0;
        ++state.mulGeneration;
        lock.unlock();
        state.mulCondition.notify_all();
        return status;
    }

    state.mulCondition.wait(lock, [&state, generation] {
        return state.mulGeneration != generation || state.mulFailed;
    });
    return state.mulFailed ? -1 : 0;
}

extern "C" int pqc_mlkem_npu_backend_statistics(uint64_t *nttLaunches,
                                                  uint64_t *inttLaunches,
                                                  uint64_t *basemulLaunches)
{
    State &state = GetState();
    if (nttLaunches == nullptr || inttLaunches == nullptr ||
        basemulLaunches == nullptr)
        return -1;
    *nttLaunches = state.nttLaunches;
    *inttLaunches = state.inttLaunches;
    *basemulLaunches = state.basemulLaunches;
    return 0;
}

extern "C" const char *pqc_mlkem_npu_backend_last_error(void)
{
    return GetState().error.c_str();
}
