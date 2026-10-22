/**
 * @file host_layers.hpp
 * @brief FIPS 205 internal · KernelLaunch Host 分层约定（非 CANN op_host）。
 *
 * 各 stable 树 `main.cpp` 按下列分区组织（可用注释锚点检索）：
 *
 * - **[host_api]** 读标准输入、算子钉死（F205_INTERNAL_OP）、MsgLenOk、
 *   精确 D2H、写标准输出（pk/sk / sig / ok）。
 * - **[orch]** graph 一次 capture、shard 多 launch、async 同步窗口、T_io 计时。
 *
 * 构图时间单列打印，不混入对外主口径。
 */
#pragma once

#include "f205_slhdsa_internal/host_io.hpp"
