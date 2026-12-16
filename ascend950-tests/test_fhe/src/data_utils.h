/**
 * Host 侧读 bin、写 bin、检查 ACL 返回值。
 * 只服务 test_fhe 的 NTT 对拍，不参与设备上的蝶形。
 */
#pragma once
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include "acl/acl.h"

#define CHECK_ACL(cmd)                                                                 \
    do {                                                                               \
        aclError _e = (cmd);                                                           \
        if (_e != ACL_SUCCESS) {                                                       \
            std::printf("ACL 失败 %d : %s\n", static_cast<int>(_e), #cmd);             \
            return 1;                                                                  \
        }                                                                              \
    } while (0)

inline bool ReadFile(const std::string& path, void* buffer, size_t bytes)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::printf("读不到 %s\n", path.c_str());
        return false;
    }
    in.read(reinterpret_cast<char*>(buffer), static_cast<std::streamsize>(bytes));
    if (static_cast<size_t>(in.gcount()) != bytes) {
        std::printf("%s 长度不是 %zu\n", path.c_str(), bytes);
        return false;
    }
    return true;
}

inline bool WriteFile(const std::string& path, const void* buffer, size_t bytes)
{
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        std::printf("写不了 %s\n", path.c_str());
        return false;
    }
    out.write(reinterpret_cast<const char*>(buffer), static_cast<std::streamsize>(bytes));
    return static_cast<bool>(out);
}
