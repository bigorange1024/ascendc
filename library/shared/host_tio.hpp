/**
 * @file host_tio.hpp
 * @brief PQC Host T_io 口径（与 FIPS 205 对齐）：input 已在 NPU → 标准输出 Host 可读。
 *
 * 窗界：大块输入 H2D（及 LUT/workspace 预置）完成之后起表；含 kernel launch /
 * stream sync / 段间必要拷贝 / 最终标准输出 D2H；不含构图、读盘、拼包、诊断 D2H。
 *
 * 打印格式与 SLH-DSA Host 一致，便于 lean 脚本统一解析：
 *   [T_io] us=… launches=… syncs=… shard=… async=… graph=… N=…
 *
 * 注意：部分 stable 树 CMake 未把 `library/shared` 加入 include（尤其 ML-DSA
 * aiv-ntt）。那些树在 main.cpp 内联同等打印，不强制 #include 本头。
 */
#pragma once

#include <chrono>
#include <cstdint>
#include <cstdio>

namespace pqc_host_tio {

inline long long UsSince(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::steady_clock::now() - t0)
        .count();
}

/** 与 F205 同形；F203/F204 1-launch 时 shard=async=graph=0。 */
inline void PrintTio(long long tioUs, uint32_t launches, uint32_t syncs, uint32_t shard,
                     uint32_t asyncOrch, uint32_t graphOrch, uint32_t nInst) {
    std::printf(
        "[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u "
        "/* 输入已在NPU→标准输出Host可读；不含构图 */\n",
        tioUs, launches, syncs, shard, asyncOrch, graphOrch, nInst);
}

/** F203/F204 单 launch 便捷入口。 */
inline void PrintTio1Launch(long long tioUs, uint32_t nInst) {
    PrintTio(tioUs, 1u, 1u, 0u, 0u, 0u, nInst);
}

}  // namespace pqc_host_tio
