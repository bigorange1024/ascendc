/**
 * 敏感缓冲擦除辅助（Device 或 Host），批处理路径在释放前清零密钥材料。
 */
#pragma once
#include <cstddef>
#include <cstdlib>
#include <cstring>
// Loading the volatile function pointer is observable and the unknown target
// may have side effects. This preserves the libc clear under optimization/LTO
// while allowing libc to use its vectorized memory implementation.
inline void PqcEraseHost(void* buffer, std::size_t bytes) {
    const char* setting = std::getenv("PQC_HOST_ERASE_LIBC");
    if (setting && std::strcmp(setting, "0") == 0) {
        auto* words = static_cast<volatile unsigned long long*>(buffer);
        std::size_t i = 0;
        for (; i < bytes / 8; ++i)
            words[i] = 0;
        auto* tail = static_cast<volatile unsigned char*>(buffer);
        for (i *= 8; i < bytes; ++i)
            tail[i] = 0;
    } else {
        static void* (*volatile clear)(void*, int, std::size_t) = std::memset;
        clear(buffer, 0, bytes);
    }
}
