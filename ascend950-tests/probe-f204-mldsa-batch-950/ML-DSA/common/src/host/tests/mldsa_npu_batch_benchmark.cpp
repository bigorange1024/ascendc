/**
 * ML-DSA KeyGen 批基准（Host ELF 入口对照源）。
 *
 * 与 Sign/Verify throughput_benchmark 分流：KeyGen 常把每轮耗时打在 stderr
 *（iteration_done … elapsed_ms=…），execute.py 据此换算 host_us。
 * 正式 KPI 仍是 Host API 墙钟，不是 device Event。
 */
#include "pqc/mldsa_npu.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

enum class Job {
    Full,
    Keygen,
    Sign,
    Verify
};

Job BenchmarkJob() {
    const char* raw = std::getenv("PQC_MLDSA_BENCH_JOB");
    if (raw == nullptr || raw[0] == '\0' || std::string(raw) == "full")
        return Job::Full;
    if (std::string(raw) == "keygen")
        return Job::Keygen;
    if (std::string(raw) == "sign")
        return Job::Sign;
    if (std::string(raw) == "verify")
        return Job::Verify;
    throw std::runtime_error("PQC_MLDSA_BENCH_JOB must be full, keygen, sign, or verify");
}

const char* JobName(Job job) {
    switch (job) {
    case Job::Full:
        return "full";
    case Job::Keygen:
        return "keygen";
    case Job::Sign:
        return "sign";
    case Job::Verify:
        return "verify";
    }
    return "unknown";
}

std::vector<pqc_mldsa_parameter_t> BenchmarkParameters() {
    const char* raw = std::getenv("PQC_MLDSA_PARAMETER");
    if (raw == nullptr || raw[0] == '\0' || std::string(raw) == "all")
        return {PQC_MLDSA_44, PQC_MLDSA_65, PQC_MLDSA_87};
    if (std::string(raw) == "44")
        return {PQC_MLDSA_44};
    if (std::string(raw) == "65")
        return {PQC_MLDSA_65};
    if (std::string(raw) == "87")
        return {PQC_MLDSA_87};
    throw std::runtime_error("PQC_MLDSA_PARAMETER must be 44, 65, 87, or all");
}

void PrintKeygenPlan(
    pqc_mldsa_parameter_t parameter, int mixGroups, int batch, int shakeStates, int hashStates) {
    int k = 0;
    int l = 0;
    if (parameter == PQC_MLDSA_44) {
        k = 4;
        l = 4;
    } else if (parameter == PQC_MLDSA_65) {
        k = 6;
        l = 5;
    } else {
        k = 8;
        l = 7;
    }
    const auto workers = [mixGroups](int aivTasks) {
        return std::min(2 * mixGroups, aivTasks);
    };
    const int matrixGroups = (batch * k * l + shakeStates - 1) / shakeStates;
    const int etaGroups = (batch * (k + l) + shakeStates - 1) / shakeStates;
    const int hashGroups = (batch + hashStates - 1) / hashStates;
    std::cerr << "keygen_plan ML-DSA-" << static_cast<int>(parameter)
              << " aiv_workers(seed/sample/s1ntt/pointwise/row/pack/hash)=" << workers(batch) << '/'
              << workers(matrixGroups + etaGroups) << '/' << workers(batch * l) << '/'
              << workers(batch * k * l) << '/' << workers(batch * k) << '/' << workers(batch * k)
              << '/' << workers(hashGroups) << " shake_streams=" << batch * (k * l + k + l + 2)
              << " shake_states_per_aiv=" << shakeStates << " hash_states_per_aiv=" << hashStates
              << std::endl;
}

int PositiveEnvironment(const char* name, int fallback) {
    const char* raw = std::getenv(name);
    if (raw == nullptr || raw[0] == '\0')
        return fallback;
    char* end = nullptr;
    const long value = std::strtol(raw, &end, 10);
    if (end == raw || *end != '\0' || value <= 0 || value > 1000000L)
        throw std::runtime_error(std::string(name) + " must be positive");
    return static_cast<int>(value);
}

int NonnegativeEnvironment(const char* name, int fallback) {
    const char* raw = std::getenv(name);
    if (raw == nullptr || raw[0] == '\0')
        return fallback;
    char* end = nullptr;
    const long value = std::strtol(raw, &end, 10);
    if (end == raw || *end != '\0' || value < 0 || value > 1000000L)
        throw std::runtime_error(std::string(name) + " must be nonnegative");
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
    throw std::runtime_error(std::string(name) + " must be 0 or 1");
}

bool VerifyNegativeTestsEnabled() {
    return BinaryEnvironment("PQC_MLDSA_VERIFY_NEGATIVE_TESTS", 0) != 0;
}

bool BulkVerifyEnabled() {
    return BinaryEnvironment("PQC_MLDSA_BULK_VERIFY", 0) != 0;
}

bool BulkKeygenEnabled() {
    return BinaryEnvironment("PQC_MLDSA_BULK_KEYGEN", 0) != 0;
}

bool FixedVerifyKeyEnabled() {
    return BinaryEnvironment("PQC_MLDSA_BULK_FIXED_KEY", 0) != 0;
}

bool MsprofForceParseEnabled() {
    if (BinaryEnvironment("PQC_MSPROF_FORCE_PARSE", 0) != 0)
        return true;
    std::ifstream marker("./force_msprof_parse");
    return marker.good();
}

uint32_t BenchmarkSeedBase() {
    const char* raw = std::getenv("PQC_MLDSA_BENCH_SEED");
    if (raw == nullptr || raw[0] == '\0')
        return 0x9e3779b9U;
    char* end = nullptr;
    const unsigned long value = std::strtoul(raw, &end, 0);
    if (end == raw || *end != '\0' || value > 0xffffffffUL)
        throw std::runtime_error("PQC_MLDSA_BENCH_SEED must fit in uint32");
    return static_cast<uint32_t>(value);
}

void Fill(std::vector<uint8_t>& buffer, uint32_t seed) {
    uint32_t state = seed | 1U;
    for (uint8_t& byte : buffer) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        byte = static_cast<uint8_t>(state);
    }
}

struct Request {
    explicit Request(const pqc_mldsa_sizes_t& sizes, uint32_t seed, size_t messageBytes)
        : publicKey(sizes.public_key), secretKey(sizes.secret_key), signature(sizes.signature),
          keySeed(sizes.seed), randomness(sizes.randomness), message(messageBytes),
          expectedPublicKey(sizes.public_key), expectedSecretKey(sizes.secret_key),
          expectedSignature(sizes.signature) {
        Fill(keySeed, seed);
        Fill(randomness, seed ^ 0xa5a5a5a5U);
        Fill(message, seed ^ 0x3c6ef372U);
    }
    std::vector<uint8_t> publicKey;
    std::vector<uint8_t> secretKey;
    std::vector<uint8_t> signature;
    std::vector<uint8_t> keySeed;
    std::vector<uint8_t> randomness;
    std::vector<uint8_t> message;
    std::vector<uint8_t> expectedPublicKey;
    std::vector<uint8_t> expectedSecretKey;
    std::vector<uint8_t> expectedSignature;
    std::array<double, 3> fullPhaseUs{};
};

class Executor {
public:
    Executor(pqc_mldsa_parameter_t parameter, int batch, Job job, size_t messageBytes)
        : parameter_(parameter), batch_(batch), job_(job), statuses_(batch, PQC_SUCCESS) {
        if (pqc_mldsa_npu_sizes(parameter_, &sizes_) != PQC_SUCCESS)
            throw std::runtime_error("ML-DSA size query failed");
        requests_.reserve(batch_);
        workers_.reserve(batch_);
        const uint32_t seedBase = BenchmarkSeedBase();
        // Fill maps seeds to odd xorshift states. Step by two in the bulk
        // KeyGen campaign so adjacent requests do not share the same seed.
        const uint32_t seedStep = BulkKeygenEnabled() && job_ == Job::Keygen ? 2U : 1U;
        for (int i = 0; i < batch_; ++i)
            requests_.emplace_back(
                sizes_, seedBase + seedStep * static_cast<uint32_t>(i), messageBytes);
        PrepareAndReferenceInputs();
        bulkKeygen_ = BulkKeygenEnabled() && job_ == Job::Keygen;
        if (bulkKeygen_) {
            bulkKeySeeds_.resize(static_cast<size_t>(batch_) * sizes_.seed);
            bulkKeyPublicKeys_.resize(static_cast<size_t>(batch_) * sizes_.public_key);
            bulkKeySecretKeys_.resize(static_cast<size_t>(batch_) * sizes_.secret_key);
            for (int i = 0; i < batch_; ++i) {
                const Request& request = requests_[static_cast<size_t>(i)];
                std::copy(request.keySeed.begin(),
                          request.keySeed.end(),
                          bulkKeySeeds_.begin() + static_cast<size_t>(i) * sizes_.seed);
            }
            return;
        }
        bulkVerify_ = BulkVerifyEnabled() && job_ == Job::Verify && parameter_ == PQC_MLDSA_44;
        if (bulkVerify_) {
            bulkMessages_.resize(static_cast<size_t>(batch_) * messageBytes);
            bulkPublicKeys_.resize(static_cast<size_t>(batch_) * sizes_.public_key);
            bulkSignatures_.resize(static_cast<size_t>(batch_) * sizes_.signature);
            bulkDeviceStatuses_.resize(static_cast<size_t>(batch_));
            for (int i = 0; i < batch_; ++i) {
                const Request& request = requests_[static_cast<size_t>(i)];
                std::copy(request.message.begin(),
                          request.message.end(),
                          bulkMessages_.begin() + static_cast<size_t>(i) * messageBytes);
                std::copy(request.publicKey.begin(),
                          request.publicKey.end(),
                          bulkPublicKeys_.begin() + static_cast<size_t>(i) * sizes_.public_key);
                std::copy(request.signature.begin(),
                          request.signature.end(),
                          bulkSignatures_.begin() + static_cast<size_t>(i) * sizes_.signature);
            }
            return;
        }
        try {
            for (int i = 0; i < batch_; ++i)
                workers_.emplace_back([this, i] {
                    Worker(i);
                });
        } catch (...) {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                stopping_ = true;
                ++generation_;
            }
            startCondition_.notify_all();
            for (std::thread& worker : workers_)
                if (worker.joinable())
                    worker.join();
            throw;
        }
        std::unique_lock<std::mutex> lock(mutex_);
        completionCondition_.wait(lock, [this] {
            return ready_ == batch_;
        });
    }

    ~Executor() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
            ++generation_;
        }
        startCondition_.notify_all();
        for (std::thread& worker : workers_)
            if (worker.joinable())
                worker.join();
    }

    double Run(const char* phase, int iteration) {
        pqc_mldsa_npu_statistics_t before{};
        if (pqc_mldsa_npu_statistics(&before) != PQC_SUCCESS)
            throw std::runtime_error("statistics query failed before iteration");
        const auto begin = Clock::now();
        if (bulkKeygen_) {
            const int launchStatus =
                pqc_mldsa_npu_keypair_batch_from_seed(parameter_,
                                                      bulkKeyPublicKeys_.data(),
                                                      bulkKeyPublicKeys_.size(),
                                                      bulkKeySecretKeys_.data(),
                                                      bulkKeySecretKeys_.size(),
                                                      bulkKeySeeds_.data(),
                                                      bulkKeySeeds_.size(),
                                                      static_cast<size_t>(batch_));
            const auto end = Clock::now();
            if (launchStatus != PQC_SUCCESS)
                throw std::runtime_error(std::string("bulk KeyGen launch failed: ") +
                                         pqc_mldsa_npu_last_error());
            for (int i = 0; i < batch_; ++i) {
                Request& request = requests_[static_cast<size_t>(i)];
                std::copy_n(bulkKeyPublicKeys_.begin() + static_cast<size_t>(i) * sizes_.public_key,
                            sizes_.public_key,
                            request.publicKey.begin());
                std::copy_n(bulkKeySecretKeys_.begin() + static_cast<size_t>(i) * sizes_.secret_key,
                            sizes_.secret_key,
                            request.secretKey.begin());
                // Outside the API timer, check every independent request in
                // every sample rather than only the last iteration.
                if (request.publicKey != request.expectedPublicKey ||
                    request.secretKey != request.expectedSecretKey)
                    throw std::runtime_error("bulk KeyGen byte-exact mismatch");
                statuses_[static_cast<size_t>(i)] = PQC_SUCCESS;
            }
            pqc_mldsa_npu_statistics_t after{};
            if (pqc_mldsa_npu_statistics(&after) != PQC_SUCCESS)
                throw std::runtime_error("statistics query failed after bulk KeyGen");
            const double elapsedUs = std::chrono::duration<double, std::micro>(end - begin).count();
            std::cerr << "iteration_done ML-DSA-" << static_cast<int>(parameter_)
                      << " phase=" << phase << " iteration=" << iteration
                      << " elapsed_ms=" << std::fixed << std::setprecision(3)
                      << std::setprecision(6) << elapsedUs / 1000.0
                      << " keygen_launches=" << after.keygen_launches - before.keygen_launches
                      << " shake_streams="
                      << after.keygen_shake_streams - before.keygen_shake_streams
                      << " bulk_keygen=1" << std::endl;
            return elapsedUs;
        }
        if (bulkVerify_) {
            const int launchStatus = pqc_mldsa_npu_verify_batch44(bulkSignatures_.data(),
                                                                  sizes_.signature,
                                                                  bulkMessages_.data(),
                                                                  requests_[0].message.size(),
                                                                  requests_[0].message.size(),
                                                                  nullptr,
                                                                  0,
                                                                  0,
                                                                  bulkPublicKeys_.data(),
                                                                  sizes_.public_key,
                                                                  bulkDeviceStatuses_.data(),
                                                                  static_cast<size_t>(batch_));
            const auto end = Clock::now();
            if (launchStatus != PQC_SUCCESS)
                throw std::runtime_error(std::string("bulk Verify launch failed: ") +
                                         pqc_mldsa_npu_last_error());
            for (int i = 0; i < batch_; ++i)
                statuses_[static_cast<size_t>(i)] = bulkDeviceStatuses_[static_cast<size_t>(i)] == 0
                                                        ? PQC_SUCCESS
                                                        : PQC_ERROR_VERIFY;
            const double elapsedUs = std::chrono::duration<double, std::micro>(end - begin).count();
            std::cerr << "iteration_done ML-DSA-" << static_cast<int>(parameter_)
                      << " phase=" << phase << " iteration=" << iteration
                      << " elapsed_ms=" << std::fixed << std::setprecision(3) << elapsedUs / 1000.0
                      << " launches=1 mean_active=" << batch_ << " bulk_verify=1" << std::endl;
            return elapsedUs;
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            completed_ = 0;
            ++generation_;
        }
        startCondition_.notify_all();
        {
            std::unique_lock<std::mutex> lock(mutex_);
            while (!completionCondition_.wait_for(lock, std::chrono::seconds(10), [this] {
                return completed_ == batch_;
            })) {
                pqc_mldsa_npu_statistics_t statistics{};
                (void) pqc_mldsa_npu_statistics(&statistics);
                std::cerr << "progress ML-DSA-" << static_cast<int>(parameter_)
                          << " phase=" << phase << " iteration=" << iteration
                          << " completed=" << completed_ << '/' << batch_
                          << " batches=" << statistics.batches
                          << " keygen_launches=" << statistics.keygen_launches
                          << " polynomials=" << statistics.polynomials
                          << " padded=" << statistics.padded_polynomials << std::endl;
            }
        }
        const auto end = Clock::now();
        for (size_t index = 0; index < statuses_.size(); ++index) {
            const int status = statuses_[index];
            if (status != PQC_SUCCESS) {
                const Request& request = requests_[index];
                const bool publicKeyMatches = request.publicKey == request.expectedPublicKey;
                const bool secretKeyMatches = request.secretKey == request.expectedSecretKey;
                const auto signatureMismatch = std::mismatch(request.signature.begin(),
                                                             request.signature.end(),
                                                             request.expectedSignature.begin());
                const bool signatureMatches = signatureMismatch.first == request.signature.end();
                const size_t signatureMismatchOffset =
                    signatureMatches
                        ? request.signature.size()
                        : static_cast<size_t>(signatureMismatch.first - request.signature.begin());
                const int portableVerify = pqc_mldsa_verify(parameter_,
                                                            request.signature.data(),
                                                            request.signature.size(),
                                                            request.message.data(),
                                                            request.message.size(),
                                                            nullptr,
                                                            0,
                                                            request.expectedPublicKey.data(),
                                                            request.expectedPublicKey.size());
                std::cerr << "failure_diagnostic ML-DSA-" << static_cast<int>(parameter_)
                          << " request=" << index << " pk_match=" << (publicKeyMatches ? 1 : 0)
                          << " sk_match=" << (secretKeyMatches ? 1 : 0)
                          << " signature_match=" << (signatureMatches ? 1 : 0)
                          << " signature_mismatch_offset=" << signatureMismatchOffset
                          << " portable_verify="
                          << (portableVerify == PQC_SUCCESS ? "accept" : "reject") << std::endl;
                const char* detail = pqc_mldsa_npu_last_error();
                throw std::runtime_error(
                    std::string("ML-DSA batch failed: ") + std::to_string(status) +
                    (detail != nullptr ? " (" + std::string(detail) + ")" : ""));
            }
        }
        pqc_mldsa_npu_statistics_t after{};
        if (pqc_mldsa_npu_statistics(&after) != PQC_SUCCESS)
            throw std::runtime_error("statistics query failed after iteration");
        const double elapsedUs = std::chrono::duration<double, std::micro>(end - begin).count();
        const uint64_t active = after.polynomials - before.polynomials;
        const uint64_t batches = after.batches - before.batches;
        const uint64_t full = after.full_batches - before.full_batches;
        const uint64_t fused = after.fused_launches - before.fused_launches;
        const uint64_t keygenLaunches = after.keygen_launches - before.keygen_launches;
        const uint64_t keygenShakeStreams =
            after.keygen_shake_streams - before.keygen_shake_streams;
        const double meanActive = batches == 0 ? 0.0 : static_cast<double>(active) / batches;
        const int capacity = pqc_mldsa_npu_capacity();
        const double waveFill = capacity <= 0 ? 0.0 : meanActive / capacity;
        std::cerr << "iteration_done ML-DSA-" << static_cast<int>(parameter_) << " phase=" << phase
                  << " iteration=" << iteration << " elapsed_ms=" << std::fixed
                  << std::setprecision(3) << elapsedUs / 1000.0;
        if (job_ == Job::Keygen) {
            std::cerr << " keygen_launches=" << keygenLaunches
                      << " shake_streams=" << keygenShakeStreams;
        } else {
            std::cerr << " launches=" << batches << " mean_active=" << meanActive
                      << " wave_fill=" << waveFill << " full=" << full << " fused=" << fused;
        }
        if (job_ == Job::Full && requests_.size() == 1) {
            const auto& times = requests_[0].fullPhaseUs;
            std::cerr << " keygen_us=" << times[0] << " sign_us=" << times[1]
                      << " verify_us=" << times[2] << " timing_scope=host_api";
        }
        std::cerr << std::endl;
        return elapsedUs;
    }

    const std::array<double, 3>& FullPhaseUs() const {
        return requests_[0].fullPhaseUs;
    }

    void Validate() const {
        for (const Request& request : requests_) {
            if ((job_ == Job::Keygen || job_ == Job::Full) &&
                (request.publicKey != request.expectedPublicKey ||
                 request.secretKey != request.expectedSecretKey)) {
                if (request.publicKey != request.expectedPublicKey) {
                    const auto mismatch = std::mismatch(request.publicKey.begin(),
                                                        request.publicKey.end(),
                                                        request.expectedPublicKey.begin());
                    const size_t index =
                        static_cast<size_t>(mismatch.first - request.publicKey.begin());
                    std::cerr << "keygen_pk_mismatch index=" << index
                              << " actual=" << static_cast<unsigned>(*mismatch.first)
                              << " expected=" << static_cast<unsigned>(*mismatch.second)
                              << std::endl;
                }
                if (request.secretKey != request.expectedSecretKey) {
                    const auto mismatch = std::mismatch(request.secretKey.begin(),
                                                        request.secretKey.end(),
                                                        request.expectedSecretKey.begin());
                    const size_t index =
                        static_cast<size_t>(mismatch.first - request.secretKey.begin());
                    std::cerr << "keygen_sk_mismatch index=" << index
                              << " actual=" << static_cast<unsigned>(*mismatch.first)
                              << " expected=" << static_cast<unsigned>(*mismatch.second)
                              << std::endl;
                }
                throw std::runtime_error("NPU KeyGen output differs from portable reference");
            }
            if ((job_ == Job::Sign || job_ == Job::Full) &&
                request.signature != request.expectedSignature) {
                const auto mismatch = std::mismatch(request.signature.begin(),
                                                    request.signature.end(),
                                                    request.expectedSignature.begin());
                const size_t index =
                    static_cast<size_t>(mismatch.first - request.signature.begin());
                const int verifyStatus = pqc_mldsa_verify(parameter_,
                                                          request.signature.data(),
                                                          request.signature.size(),
                                                          request.message.data(),
                                                          request.message.size(),
                                                          nullptr,
                                                          0,
                                                          request.expectedPublicKey.data(),
                                                          request.expectedPublicKey.size());
                std::cerr << "sign_mismatch index=" << index
                          << " actual=" << static_cast<unsigned>(*mismatch.first)
                          << " expected=" << static_cast<unsigned>(*mismatch.second)
                          << " portable_verify_status=" << verifyStatus << std::endl;
                throw std::runtime_error("NPU Sign output differs from portable reference");
            }
            if ((job_ == Job::Sign || job_ == Job::Verify || job_ == Job::Full) &&
                pqc_mldsa_verify(parameter_,
                                 request.signature.data(),
                                 request.signature.size(),
                                 request.message.data(),
                                 request.message.size(),
                                 nullptr,
                                 0,
                                 request.expectedPublicKey.data(),
                                 request.expectedPublicKey.size()) != PQC_SUCCESS)
                throw std::runtime_error("portable verification rejected benchmark signature");

            // Negative-path validation deliberately runs after the timed
            // valid Verify.  Each mutation changes exactly one byte and must
            // be rejected by the NPU-backed API; these calls are correctness
            // evidence and are not included in the reported Verify latency.
            if ((job_ == Job::Verify || job_ == Job::Full) && VerifyNegativeTestsEnabled()) {
                auto mutatedSignature = request.signature;
                mutatedSignature[0] ^= 1U;
                if (pqc_mldsa_npu_verify(parameter_,
                                         mutatedSignature.data(),
                                         mutatedSignature.size(),
                                         request.message.data(),
                                         request.message.size(),
                                         nullptr,
                                         0,
                                         request.publicKey.data(),
                                         request.publicKey.size()) != PQC_ERROR_VERIFY)
                    throw std::runtime_error("NPU Verify accepted a one-byte signature mutation");

                auto mutatedMessage = request.message;
                if (mutatedMessage.empty())
                    mutatedMessage.push_back(1U);
                else
                    mutatedMessage[0] ^= 1U;
                if (pqc_mldsa_npu_verify(parameter_,
                                         request.signature.data(),
                                         request.signature.size(),
                                         mutatedMessage.data(),
                                         mutatedMessage.size(),
                                         nullptr,
                                         0,
                                         request.publicKey.data(),
                                         request.publicKey.size()) != PQC_ERROR_VERIFY)
                    throw std::runtime_error("NPU Verify accepted a one-byte message mutation");

                auto mutatedPublicKey = request.publicKey;
                mutatedPublicKey[0] ^= 1U;
                if (pqc_mldsa_npu_verify(parameter_,
                                         request.signature.data(),
                                         request.signature.size(),
                                         request.message.data(),
                                         request.message.size(),
                                         nullptr,
                                         0,
                                         mutatedPublicKey.data(),
                                         mutatedPublicKey.size()) != PQC_ERROR_VERIFY)
                    throw std::runtime_error("NPU Verify accepted a one-byte public-key mutation");
                std::cerr << "verify_negative_tests ML-DSA-" << static_cast<int>(parameter_)
                          << " signature=reject message=reject pk=reject" << std::endl;
            }
        }
        std::cerr << "validation_pass ML-DSA-" << static_cast<int>(parameter_)
                  << " job=" << JobName(job_) << " requests=" << requests_.size() << std::endl;
    }

private:
    void PrepareAndReferenceInputs() {
        static const std::array<uint8_t, 0> context{};
        const bool fixedVerifyKey =
            job_ == Job::Verify && BulkVerifyEnabled() && FixedVerifyKeyEnabled();
        for (size_t index = 0; index < requests_.size(); ++index) {
            Request& request = requests_[index];
            if (fixedVerifyKey && index != 0) {
                request.expectedPublicKey = requests_[0].expectedPublicKey;
                request.expectedSecretKey = requests_[0].expectedSecretKey;
            } else if (pqc_mldsa_keypair_from_seed(parameter_,
                                                   request.expectedPublicKey.data(),
                                                   request.expectedPublicKey.size(),
                                                   request.expectedSecretKey.data(),
                                                   request.expectedSecretKey.size(),
                                                   request.keySeed.data(),
                                                   request.keySeed.size()) != PQC_SUCCESS) {
                throw std::runtime_error("portable KeyGen failed during benchmark preparation");
            }
            if (job_ != Job::Keygen &&
                pqc_mldsa_sign_with_randomness(parameter_,
                                               request.expectedSignature.data(),
                                               request.expectedSignature.size(),
                                               request.message.data(),
                                               request.message.size(),
                                               context.data(),
                                               context.size(),
                                               request.randomness.data(),
                                               request.randomness.size(),
                                               request.expectedSecretKey.data(),
                                               request.expectedSecretKey.size()) != PQC_SUCCESS)
                throw std::runtime_error("portable Sign failed during benchmark preparation");

            if (job_ == Job::Sign) {
                request.publicKey = request.expectedPublicKey;
                request.secretKey = request.expectedSecretKey;
            } else if (job_ == Job::Verify) {
                request.publicKey = request.expectedPublicKey;
                request.secretKey = request.expectedSecretKey;
                request.signature = request.expectedSignature;
            }
        }
    }

    int Execute(Request& request) {
        static const std::array<uint8_t, 0> context{};
        if (job_ == Job::Sign)
            return pqc_mldsa_npu_sign_with_randomness(parameter_,
                                                      request.signature.data(),
                                                      request.signature.size(),
                                                      request.message.data(),
                                                      request.message.size(),
                                                      context.data(),
                                                      context.size(),
                                                      request.randomness.data(),
                                                      request.randomness.size(),
                                                      request.secretKey.data(),
                                                      request.secretKey.size());
        if (job_ == Job::Verify)
            return pqc_mldsa_npu_verify(parameter_,
                                        request.signature.data(),
                                        request.signature.size(),
                                        request.message.data(),
                                        request.message.size(),
                                        context.data(),
                                        context.size(),
                                        request.publicKey.data(),
                                        request.publicKey.size());

        const auto keygenStart = Clock::now();
        int status = pqc_mldsa_npu_keypair_from_seed(parameter_,
                                                     request.publicKey.data(),
                                                     request.publicKey.size(),
                                                     request.secretKey.data(),
                                                     request.secretKey.size(),
                                                     request.keySeed.data(),
                                                     request.keySeed.size());
        if (job_ == Job::Keygen)
            return status;
        const auto signStart = Clock::now();
        if (status == PQC_SUCCESS)
            status = pqc_mldsa_npu_sign_with_randomness(parameter_,
                                                        request.signature.data(),
                                                        request.signature.size(),
                                                        request.message.data(),
                                                        request.message.size(),
                                                        context.data(),
                                                        context.size(),
                                                        request.randomness.data(),
                                                        request.randomness.size(),
                                                        request.secretKey.data(),
                                                        request.secretKey.size());
        const auto verifyStart = Clock::now();
        if (status == PQC_SUCCESS)
            status = pqc_mldsa_npu_verify(parameter_,
                                          request.signature.data(),
                                          request.signature.size(),
                                          request.message.data(),
                                          request.message.size(),
                                          context.data(),
                                          context.size(),
                                          request.publicKey.data(),
                                          request.publicKey.size());
        const auto verifyEnd = Clock::now();
        request.fullPhaseUs = {
            std::chrono::duration<double, std::micro>(signStart - keygenStart).count(),
            std::chrono::duration<double, std::micro>(verifyStart - signStart).count(),
            std::chrono::duration<double, std::micro>(verifyEnd - verifyStart).count()};
        return status;
    }

    void Worker(int index) {
        uint64_t observed = 0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            ++ready_;
        }
        completionCondition_.notify_one();
        while (true) {
            {
                std::unique_lock<std::mutex> lock(mutex_);
                startCondition_.wait(lock, [this, observed] {
                    return stopping_ || generation_ != observed;
                });
                if (stopping_)
                    return;
                observed = generation_;
            }
            const int status = Execute(requests_[index]);
            {
                std::lock_guard<std::mutex> lock(mutex_);
                statuses_[index] = status;
                ++completed_;
            }
            completionCondition_.notify_one();
        }
    }

    pqc_mldsa_parameter_t parameter_;
    int batch_;
    Job job_;
    pqc_mldsa_sizes_t sizes_{};
    std::vector<Request> requests_;
    std::vector<int> statuses_;
    std::vector<std::thread> workers_;
    std::mutex mutex_;
    std::condition_variable startCondition_;
    std::condition_variable completionCondition_;
    uint64_t generation_ = 0;
    int ready_ = 0;
    int completed_ = 0;
    bool stopping_ = false;
    bool bulkKeygen_ = false;
    bool bulkVerify_ = false;
    std::vector<uint8_t> bulkKeySeeds_;
    std::vector<uint8_t> bulkKeyPublicKeys_;
    std::vector<uint8_t> bulkKeySecretKeys_;
    std::vector<uint8_t> bulkMessages_;
    std::vector<uint8_t> bulkPublicKeys_;
    std::vector<uint8_t> bulkSignatures_;
    std::vector<int32_t> bulkDeviceStatuses_;
};

} // namespace

int main() {
    try {
        std::cout.setf(std::ios::unitbuf);
        std::cerr.setf(std::ios::unitbuf);
        std::cerr << "initializing ML-DSA NPU backend" << std::endl;
        if (pqc_mldsa_npu_initialize() != PQC_SUCCESS)
            throw std::runtime_error(std::string("NPU initialization failed: ") +
                                     pqc_mldsa_npu_last_error());
        const int capacity = pqc_mldsa_npu_capacity();
        const Job job = BenchmarkJob();
        const bool cubeKeygen = BinaryEnvironment("PQC_MLDSA_KEYGEN_CUBE", 0) != 0;
        const bool smallCubeKeygen = BinaryEnvironment("PQC_MLDSA_KEYGEN_SMALL_CUBE", 0) != 0;
        if ((cubeKeygen || smallCubeKeygen) && (job != Job::Keygen || !BulkKeygenEnabled()))
            throw std::runtime_error(
                "Cube benchmark requires job=keygen and PQC_MLDSA_BULK_KEYGEN=1");
        const int lanes = PositiveEnvironment("PQC_MLDSA_LANES", 24);
        const int coalesceUs = PositiveEnvironment("PQC_MLDSA_COALESCE_US", 5000);
        const int latencyMode = BinaryEnvironment("PQC_MLDSA_LATENCY_MODE", 1);
        const int batch = PositiveEnvironment("PQC_BENCH_BATCH", capacity);
        const int warmups = NonnegativeEnvironment("PQC_BENCH_WARMUPS", 2);
        const int iterations = PositiveEnvironment("PQC_BENCH_ITERATIONS", 10);
        const int messageBytes = PositiveEnvironment("PQC_MLDSA_MESSAGE_BYTES", 64);
        std::cerr << "ML-DSA NPU ready capacity=" << capacity << " lanes_per_aiv=" << lanes
                  << " mix_core_groups=" << capacity / (2 * lanes) << " coalesce_us=" << coalesceUs
                  << " latency_mode=" << latencyMode << " batch=" << batch << " warmups=" << warmups
                  << " iterations=" << iterations << " job=" << JobName(job)
                  << " message_bytes=" << messageBytes << " keygen_batch_capacity="
                  << PositiveEnvironment("PQC_MLDSA_KEYGEN_BATCH_CAPACITY", 16)
                  << " cube_keygen=" << cubeKeygen << std::endl;
        const auto runParameter = [&](pqc_mldsa_parameter_t parameter) {
            if (job == Job::Keygen)
                PrintKeygenPlan(
                    parameter,
                    capacity / (2 * lanes),
                    BulkKeygenEnabled() ? batch : 1,
                    PositiveEnvironment(BulkKeygenEnabled() ? "PQC_MLDSA_BATCH_SHAKE_STATES"
                                                            : "PQC_MLDSA_KEYGEN_SHAKE_STATES",
                                        PositiveEnvironment("PQC_MLDSA_KEYGEN_SHAKE_STATES", 1)),
                    PositiveEnvironment(
                        BulkKeygenEnabled() ? "PQC_MLDSA_BATCH_HASH_STATES"
                                            : "PQC_MLDSA_KEYGEN_HASH_STATES",
                        PositiveEnvironment(
                            "PQC_MLDSA_KEYGEN_HASH_STATES",
                            PositiveEnvironment("PQC_MLDSA_KEYGEN_SHAKE_STATES", 1))));
            std::cerr << "preparing ML-DSA-" << static_cast<int>(parameter) << " workers=" << batch
                      << std::endl;
            Executor executor(parameter, batch, job, static_cast<size_t>(messageBytes));
            std::cerr << "workers ready ML-DSA-" << static_cast<int>(parameter) << std::endl;
            pqc_mldsa_npu_statistics_t before{};
            if (pqc_mldsa_npu_statistics(&before) != PQC_SUCCESS)
                throw std::runtime_error("statistics query failed");
            for (int i = 0; i < warmups; ++i) {
                std::cerr << "warmup ML-DSA-" << static_cast<int>(parameter) << " " << (i + 1)
                          << '/' << warmups << std::endl;
                (void) executor.Run("warmup", i + 1);
            }
            double totalUs = 0.0;
            std::array<double, 3> totalPhaseUs{};
            for (int i = 0; i < iterations; ++i) {
                std::cerr << "measure ML-DSA-" << static_cast<int>(parameter) << " " << (i + 1)
                          << '/' << iterations << std::endl;
                totalUs += executor.Run("measure", i + 1);
                if (job == Job::Full && batch == 1) {
                    const auto& times = executor.FullPhaseUs();
                    for (size_t phase = 0; phase < totalPhaseUs.size(); ++phase)
                        totalPhaseUs[phase] += times[phase];
                }
            }
            executor.Validate();
            const double meanUs = totalUs / iterations;
            pqc_mldsa_npu_statistics_t after{};
            if (pqc_mldsa_npu_statistics(&after) != PQC_SUCCESS)
                throw std::runtime_error("statistics query failed");
            const uint64_t active = after.polynomials - before.polynomials;
            const uint64_t padded = after.padded_polynomials - before.padded_polynomials;
            const uint64_t kernelBatches = after.batches - before.batches;
            const uint64_t fullBatches = after.full_batches - before.full_batches;
            const uint64_t nttLaunches = after.ntt_launches - before.ntt_launches;
            const uint64_t inttLaunches = after.intt_launches - before.intt_launches;
            const uint64_t pointwiseLaunches = after.pointwise_launches - before.pointwise_launches;
            const uint64_t pointwiseAccLaunches =
                after.pointwise_acc_launches - before.pointwise_acc_launches;
            const uint64_t fusedLaunches = after.fused_launches - before.fused_launches;
            const uint64_t rejectLaunches = after.reject_launches - before.reject_launches;
            const uint64_t rejectCandidates = after.reject_candidates - before.reject_candidates;
            const uint64_t rejectS2 = after.reject_s2 - before.reject_s2;
            const uint64_t rejectZ = after.reject_z - before.reject_z;
            const uint64_t rejectT0 = after.reject_t0 - before.reject_t0;
            const uint64_t keygenLaunches = after.keygen_launches - before.keygen_launches;
            const uint64_t keygenShakeStreams =
                after.keygen_shake_streams - before.keygen_shake_streams;
            const double laneFill =
                padded == 0 ? 0.0 : static_cast<double>(active) / static_cast<double>(padded);
            const double meanActive = kernelBatches == 0 ? 0.0
                                                         : static_cast<double>(active) /
                                                               static_cast<double>(kernelBatches);
            const double deviceWaveFill = capacity == 0 ? 0.0 : meanActive / capacity;
            std::cout << "ML-DSA-" << static_cast<int>(parameter) << " backend=" << "hybrid-npu-"
                      << JobName(job) << ((cubeKeygen || smallCubeKeygen) ? "-cube-aiv" : "-aiv")
                      << " batch=" << batch << " warmups=" << warmups
                      << " iterations=" << iterations << " mean_batch_us=" << std::fixed
                      << std::setprecision(3) << meanUs
                      << " ops_per_second=" << (static_cast<double>(batch) * 1.0e6 / meanUs)
                      << " lane_fill=" << laneFill << " device_wave_fill=" << deviceWaveFill
                      << " mean_active_per_launch=" << meanActive << " full_batches=" << fullBatches
                      << " kernel_batches=" << kernelBatches << " ntt_launches=" << nttLaunches
                      << " intt_launches=" << inttLaunches
                      << " pointwise_launches=" << pointwiseLaunches
                      << " pointwise_acc_launches=" << pointwiseAccLaunches
                      << " fused_launches=" << fusedLaunches
                      << " reject_launches=" << rejectLaunches << " reject_mean_active="
                      << (rejectLaunches == 0 ? 0.0
                                              : static_cast<double>(rejectCandidates) /
                                                    static_cast<double>(rejectLaunches))
                      << " reject_s2=" << rejectS2 << " reject_z=" << rejectZ
                      << " reject_t0=" << rejectT0;
            std::cout << " keygen_launches=" << keygenLaunches
                      << " keygen_shake_streams=" << keygenShakeStreams;
            if (job == Job::Keygen && BulkKeygenEnabled()) {
                const char* mode = std::getenv("PQC_MLDSA_BULK_EXPANDA_CUBE");
                std::cout << " expanda_backend="
                          << (mode && std::string(mode) == "3"   ? "cube_split3"
                              : mode && std::string(mode) == "2" ? "cube_direct2"
                                                                 : "aiv")
                          << " ntt_backend="
                          << (cubeKeygen ? "cube"
                              : smallCubeKeygen
                                  ? (BinaryEnvironment("PQC_MLDSA_KEYGEN_CUBE_INVERSE", 0)
                                         ? "cube-forward+inverse"
                                         : "cube-small-forward+aiv-inverse")
                                  : "aiv");
            }
            if (batch == 1)
                std::cout << ' ' << JobName(job) << "_us=" << meanUs;
            if (job == Job::Full && batch == 1)
                std::cout << " keygen_us=" << totalPhaseUs[0] / iterations
                          << " sign_us=" << totalPhaseUs[1] / iterations
                          << " verify_us=" << totalPhaseUs[2] / iterations
                          << " timing_scope=host_api statistic=mean";
            std::cout << '\n';
        };
        int parameterFailures = 0;
        for (pqc_mldsa_parameter_t parameter : BenchmarkParameters()) {
            try {
                runParameter(parameter);
            } catch (const std::exception& error) {
                ++parameterFailures;
                std::cerr << "parameter_failed ML-DSA-" << static_cast<int>(parameter)
                          << " error=" << error.what() << std::endl;
            }
        }
        if (parameterFailures != 0)
            throw std::runtime_error(std::to_string(parameterFailures) +
                                     " ML-DSA parameter set(s) failed");
        pqc_mldsa_npu_statistics_t statistics{};
        if (pqc_mldsa_npu_statistics(&statistics) != PQC_SUCCESS)
            throw std::runtime_error("statistics query failed");
        std::cout << "launches ntt=" << statistics.ntt_launches
                  << " intt=" << statistics.intt_launches
                  << " pointwise=" << statistics.pointwise_launches
                  << " pointwise_acc=" << statistics.pointwise_acc_launches
                  << " fused=" << statistics.fused_launches
                  << " reject=" << statistics.reject_launches
                  << " reject_candidates=" << statistics.reject_candidates
                  << " reject_s2=" << statistics.reject_s2 << " reject_z=" << statistics.reject_z
                  << " reject_t0=" << statistics.reject_t0
                  << " keygen=" << statistics.keygen_launches
                  << " keygen_shake_streams=" << statistics.keygen_shake_streams
                  << " polynomials=" << statistics.polynomials
                  << " padded=" << statistics.padded_polynomials
                  << " batches=" << statistics.batches
                  << " full_batches=" << statistics.full_batches
                  << " maximum_batch=" << statistics.maximum_batch << '\n';
        if (MsprofForceParseEnabled()) {
            throw std::runtime_error("msprof forced parse after successful validation");
        }
        pqc_mldsa_npu_finalize();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        pqc_mldsa_npu_finalize();
        return 1;
    }
}
