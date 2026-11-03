/**
 * 敏感缓冲擦除辅助（Device 或 Host），批处理路径在释放前清零密钥材料。
 */
#pragma once
#include <acl/acl.h>
#include "aclrtlaunch_pqc_secure_zero.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>

// Runtime allocations and request strides are multiples of 32 bytes. Keep
// small clears in the runtime; distribute large clears over the actual AIVs.
inline aclError PqcEraseDevice(void* buffer, size_t bytes, aclrtStream stream, int aivs) {
    const char* setting = std::getenv("PQC_DEVICE_ERASE_KERNEL");
    if (bytes >= (1U << 20) && bytes % 32 == 0 && (!setting || std::strcmp(setting, "0") != 0)) {
        const uint32_t blocks = static_cast<uint32_t>(
            std::max<size_t>(1, std::min<size_t>(std::max(aivs, 1), (bytes + 8191) / 8192)));
        return static_cast<aclError>(ACLRT_LAUNCH_KERNEL(pqc_secure_zero)(
            blocks, stream, buffer, static_cast<uint64_t>(bytes)));
    }
    return aclrtMemsetAsync(buffer, bytes, 0, bytes, stream);
}
