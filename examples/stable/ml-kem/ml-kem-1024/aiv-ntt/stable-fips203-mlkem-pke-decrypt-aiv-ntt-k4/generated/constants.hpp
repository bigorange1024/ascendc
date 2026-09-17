/**
 * 【stable 交付副本 · 2026-09-17】
 * 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/…/generated/constants.hpp
 * 角色：ML-KEM-1024 pke-decrypt · 路线 aiv-ntt；自 incubating 同名算子复制晋级。
 * 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
 *         禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
 * 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
 */
#pragma once
namespace aiv_kem {
inline constexpr int kKemRootWords=1024;
inline constexpr int kMapWords=1792;
}
