/**
 * Host 阶段计时 / Event 辅助（可选 profiling）。
 *
 * device_us 旁路采集用；对外 PERF/COMPARE 仍以 Host 墙钟为准。
 */
#pragma once
#include <acl/acl.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Opt-in diagnostic stream timestamps. They bracket kernels, not host copies.
class PqcStageEvents {
    std::array<aclrtEvent, 16> events_{};
    aclrtStream stream_;
    bool enabled_;
    aclError error_ = ACL_ERROR_NONE;

public:
    explicit PqcStageEvents(aclrtStream stream) : stream_(stream) {
        const char* value = std::getenv("PQC_NPU_STAGE_PROFILE");
        enabled_ = value && std::strcmp(value, "1") == 0;
        if (enabled_)
            for (auto& event : events_) {
                error_ = aclrtCreateEvent(&event);
                if (error_ != ACL_ERROR_NONE)
                    break;
            }
    }
    ~PqcStageEvents() {
        for (auto event : events_)
            if (event)
                (void) aclrtDestroyEvent(event);
    }
    aclError record(int position) {
        if (!enabled_ || error_ != ACL_ERROR_NONE)
            return error_;
        error_ = aclrtRecordEvent(events_.at(position), stream_);
        return error_;
    }
    aclError report(const char* operation, const char* const* names, int count) {
        if (!enabled_ || error_ != ACL_ERROR_NONE)
            return error_;
        for (int i = 0; i < count; ++i) {
            float milliseconds = 0;
            error_ = aclrtEventElapsedTime(&milliseconds, events_[2 * i], events_[2 * i + 1]);
            if (error_ != ACL_ERROR_NONE)
                return error_;
            std::printf(
                "stage_event,ML-DSA,%s,%s,%.6f\n", operation, names[i], milliseconds * 1000.0);
        }
        return error_;
    }
};
