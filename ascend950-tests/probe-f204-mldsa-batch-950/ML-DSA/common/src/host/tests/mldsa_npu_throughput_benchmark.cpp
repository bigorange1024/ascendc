/**
 * ML-DSA Sign/Verify 批吞吐基准（Host ELF 入口对照源）。
 *
 * 计时：每次 pqc_mldsa_npu_execute_batch 用 steady_clock 测 host_us，并旁路 device_us。
 * 输出：stdout `sample,parameter,op,batch,aivs,idx,host_us,device_us`
 * execute.py 只采 host_us → mean_host_api_us；ops_s = batch * 1e6 / mean。
 * 输入准备 / golden 在计时外；与技术说明 §12 口径一致。
 */
#include "pqc/mldsa_npu.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
void require(bool ok, const char* text) {
    if (!ok)
        throw std::runtime_error(std::string(text) + ": " + pqc_mldsa_npu_last_error());
}
int option(const char* name, int fallback, int lo, int hi) {
    const char* raw = std::getenv(name);
    if (!raw)
        return fallback;
    char* end = nullptr;
    long value = std::strtol(raw, &end, 10);
    require(*raw && !*end && value >= lo && value <= hi, name);
    return int(value);
}
double percentile(std::vector<double> values, double p) {
    std::sort(values.begin(), values.end());
    double at = (values.size() - 1) * p;
    size_t lo = size_t(at), hi = std::min(lo + 1, values.size() - 1);
    return values[lo] + (values[hi] - values[lo]) * (at - lo);
}
uint64_t next(uint64_t& state) {
    state += 0x9e3779b97f4a7c15ULL;
    uint64_t v = state;
    v = (v ^ (v >> 30)) * 0xbf58476d1ce4e5b9ULL;
    v = (v ^ (v >> 27)) * 0x94d049bb133111ebULL;
    return v ^ (v >> 31);
}
struct Request {
    std::vector<uint8_t> pk, sk, sig, expected, message, context;
    std::array<uint8_t, 32> seed{}, random{};
};
void run(pqc_mldsa_parameter_t level, int count, int warmups, int iterations) {
    pqc_mldsa_sizes_t sz{};
    require(!pqc_mldsa_sizes(level, &sz), "sizes");
    std::vector<Request> records(count);
    std::vector<pqc_mldsa_npu_batch_item_t> items(count);
    uint64_t rng = 0x20261021 + int(level);
    const int msg = option("PQC_MLDSA_MESSAGE_BYTES", 64, 0, 1 << 20),
              ctx = option("PQC_MLDSA_CONTEXT_BYTES", 0, 0, 255);
    for (int i = 0; i < count; ++i) {
        auto& r = records[i];
        r.pk.resize(sz.public_key);
        r.sk.resize(sz.secret_key);
        r.sig.resize(sz.signature);
        r.expected.resize(sz.signature);
        r.message.resize(msg);
        r.context.resize(ctx);
        for (auto& b : r.seed)
            b = uint8_t(next(rng));
        for (auto& b : r.random)
            b = uint8_t(next(rng));
        for (auto& b : r.message)
            b = uint8_t(next(rng));
        for (auto& b : r.context)
            b = uint8_t(next(rng));
        require(!pqc_mldsa_keypair_from_seed(
                    level, r.pk.data(), r.pk.size(), r.sk.data(), r.sk.size(), r.seed.data(), 32),
                "reference KeyGen");
        require(!pqc_mldsa_sign_with_randomness(level,
                                                r.expected.data(),
                                                r.expected.size(),
                                                r.message.data(),
                                                msg,
                                                r.context.data(),
                                                ctx,
                                                r.random.data(),
                                                32,
                                                r.sk.data(),
                                                r.sk.size()),
                "reference Sign");
        items[i] = {r.sig.data(),
                    r.sig.size(),
                    r.message.data(),
                    r.message.size(),
                    r.context.data(),
                    r.context.size(),
                    r.sk.data(),
                    r.sk.size(),
                    r.random.data(),
                    32,
                    0,
                    0};
    }
    for (int op = 0; op < 2; ++op) {
        if (op)
            for (int i = 0; i < count; ++i) {
                items[i].key = records[i].pk.data();
                items[i].key_size = sz.public_key;
            }
        std::vector<double> host, device;
        int aivs = 0;
        for (int sample = -warmups; sample < iterations; ++sample) {
            const auto begin = std::chrono::steady_clock::now();
            require(!pqc_mldsa_npu_execute_batch(
                        level, pqc_mldsa_batch_operation_t(op), items.data(), items.size()),
                    "batch execute");
            const double us =
                std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begin)
                    .count();
            double dev = 0;
            require(!pqc_mldsa_npu_batch_metrics(&dev, &aivs), "batch metrics");
            for (int i = 0; i < count; ++i) {
                require(items[i].status == 0, "batch item failed");
                if (!op)
                    require(items[i].attempts > 0, "Sign publishes attempt count");
                if (!op)
                    require(records[i].sig == records[i].expected, "byte-exact Sign mismatch");
            }
            std::cout << "sample," << int(level) << ',' << op << ',' << count << ',' << aivs << ','
                      << sample << ',' << us << ',' << dev << '\n';
            if (sample >= 0) {
                host.push_back(us);
                device.push_back(dev);
            }
        }
        double sum = 0, dsum = 0;
        for (double x : host)
            sum += x;
        for (double x : device)
            dsum += x;
        std::cout << "result," << int(level) << ',' << op << ',' << count << ',' << aivs << ','
                  << iterations << ',' << sum / iterations << ',' << percentile(host, .5) << ','
                  << percentile(host, .95) << ',' << dsum / iterations << ','
                  << percentile(device, .5) << ',' << percentile(device, .95) << ','
                  << count * 1e6 / (sum / iterations) << ',' << count * 1e6 / (dsum / iterations)
                  << ",PASS\n";
        if (!op) {
            int maximum = 0;
            double total = 0;
            for (const auto& q : items) {
                total += q.attempts;
                maximum = std::max(maximum, q.attempts);
            }
            std::cout << "attempt_distribution," << int(level) << ',' << count << ','
                      << total / count << ',' << maximum << '\n';
        }
    }
    const size_t savedSize = items[0].signature_size;
    items[0].signature_size = savedSize + 1;
    require(pqc_mldsa_npu_execute_batch(
                level, PQC_MLDSA_BATCH_VERIFY, items.data(), items.size()) == PQC_ERROR_BUFFER_SIZE,
            "Verify rejects trailing signature bytes");
    items[0].signature_size = savedSize;
    // Mix malformed signatures, altered messages/keys, and valid requests.
    for (int kind = 0; kind < 3; ++kind) {
        for (int i = 0; i < count; ++i)
            if (i % 2 == 0) {
                if (kind == 0)
                    records[i].sig[0] ^= 1;
                if (kind == 1)
                    records[i].pk[0] ^= 1;
                if (kind == 2 && msg)
                    records[i].message[0] ^= 1;
            }
        if (kind != 2 || msg) {
            require(!pqc_mldsa_npu_execute_batch(
                        level, PQC_MLDSA_BATCH_VERIFY, items.data(), items.size()),
                    "negative batch execute");
            for (int i = 0; i < count; ++i) {
                if (items[i].status != (i % 2 == 0 ? PQC_ERROR_VERIFY : PQC_SUCCESS))
                    std::cerr << "negative_mismatch parameter=" << int(level) << " kind=" << kind
                              << " item=" << i << " status=" << items[i].status << '\n';
                require(items[i].status == (i % 2 == 0 ? PQC_ERROR_VERIFY : PQC_SUCCESS),
                        "negative batch isolation");
            }
        }
        for (int i = 0; i < count; ++i)
            if (i % 2 == 0) {
                if (kind == 0)
                    records[i].sig[0] ^= 1;
                if (kind == 1)
                    records[i].pk[0] ^= 1;
                if (kind == 2 && msg)
                    records[i].message[0] ^= 1;
            }
    }
    std::cout << "validation_pass ML-DSA-" << int(level) << " batch=" << count
              << " byte_exact_sign=all_items verify=all_items mixed_negatives=PASS\n";
}
} // namespace
int main() {
    try {
        require(!pqc_mldsa_npu_initialize(), "initialize");
        struct Finalize {
            ~Finalize() {
                pqc_mldsa_npu_finalize();
            }
        } finalize;
        require(pqc_mldsa_npu_execute_batch(PQC_MLDSA_44, PQC_MLDSA_BATCH_SIGN, nullptr, 0) ==
                    PQC_ERROR_INVALID_ARGUMENT,
                "empty batch rejection");
        std::cout << std::fixed << std::setprecision(6);
        std::cout << "result_header,parameter,operation,batch,physical_aivs,iterations,host_mean_"
                     "us,host_p50_us,host_p95_us,device_mean_us,device_p50_us,device_p95_us,host_"
                     "ops_s,device_ops_s,validation\n";
        const int selected = option("PQC_MLDSA_PARAMETER", 0, 0, 87);
        require(!selected || selected == 44 || selected == 65 || selected == 87, "parameter");
        for (auto p : {PQC_MLDSA_44, PQC_MLDSA_65, PQC_MLDSA_87})
            if (!selected || selected == int(p))
                run(p,
                    option("PQC_BENCH_BATCH", 56, 1, 32768),
                    option("PQC_BENCH_WARMUPS", 5, 0, 1000),
                    option("PQC_BENCH_ITERATIONS", 30, 1, 10000));
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
