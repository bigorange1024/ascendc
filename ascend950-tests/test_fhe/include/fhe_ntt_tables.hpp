/**
 * FHE 阶段 1 的 GM 表布局。
 *
 * 本文件同时给设备核和 Host 用，所以只放常量，不包含 AscendC 头。
 * 表的字节和 scripts/gen_fhe_ntt_io.py 里的 OFFSETS 必须一致。
 * static_assert 锁的是这条链算出来的总长度 548160。
 *
 * 数学：环 R_q = Z_q[X]/(X^N+1)，N=65536。
 * kFheQ=134348801 是第一条素数，只作缺省常数。设备加减用 launch 传入的 q。
 * 表布局偏移不随 q 改变。表值由 gen_fhe_ntt_io.py 按当前 q 重算。
 * 正变换先乘 ψ^j，再对 ω=ψ^2 做自然序循环 NTT。
 * 循环 NTT 拆成 N1=64 与 N2=1024：
 *   沿 j2 的 1024 点 DIT（根 ω^64），点乘 ω^{k2·j1}，
 *   再沿 j1 的 64 点 DIT（根 ω^1024），最后转回自然序
 *   Y[i1·1024 + k2]。
 * 这条拆法和 host_math_ntt_intt.py 的端点已在本机对过，四条向量差为 0。
 * 逆变换用 ω^{-1} 走同一条拆分，写出时再乘 N^{-1}·ψ^{-j}。
 */
#pragma once
#include <cstdint>

// 2026-12-17 这块卡 npu-smi info -t common：Aicore Count = 28。
// 知识库里的 56 或 64 是其它 SKU 的参考，本次 launch 不用。
constexpr uint32_t kFheAivCount = 28;
constexpr uint32_t kFheN = 65536;
constexpr uint32_t kFheN1 = 64;
constexpr uint32_t kFheN2 = 1024;
constexpr uint32_t kFheQ = 134348801;
constexpr uint32_t kFheQm1 = kFheQ - 1;
constexpr uint32_t kFheColStages = 10;
constexpr uint32_t kFheColPairs = 512;
constexpr uint32_t kFheRowStages = 6;
constexpr uint32_t kFheRowPad = 64;

constexpr uint32_t kOffPsiW = 0;
constexpr uint32_t kOffPsiWs = kOffPsiW + kFheN;
constexpr uint32_t kOffColRev = kOffPsiWs + kFheN;
constexpr uint32_t kOffColW = kOffColRev + kFheN2;
constexpr uint32_t kOffColWs = kOffColW + kFheColStages * kFheColPairs;
constexpr uint32_t kOffPointW = kOffColWs + kFheColStages * kFheColPairs;
constexpr uint32_t kOffPointWs = kOffPointW + kFheN;
constexpr uint32_t kOffRowRev = kOffPointWs + kFheN;
constexpr uint32_t kOffRowU = kOffRowRev + kFheRowPad;
constexpr uint32_t kOffRowV = kOffRowU + kFheRowStages * kFheRowPad;
constexpr uint32_t kOffRowW = kOffRowV + kFheRowStages * kFheRowPad;
constexpr uint32_t kOffRowWs = kOffRowW + kFheRowStages * kFheRowPad;
constexpr uint32_t kOffInvColW = kOffRowWs + kFheRowStages * kFheRowPad;
constexpr uint32_t kOffInvColWs = kOffInvColW + kFheColStages * kFheColPairs;
constexpr uint32_t kOffInvPointW = kOffInvColWs + kFheColStages * kFheColPairs;
constexpr uint32_t kOffInvPointWs = kOffInvPointW + kFheN;
constexpr uint32_t kOffInvRowW = kOffInvPointWs + kFheN;
constexpr uint32_t kOffInvRowWs = kOffInvRowW + kFheRowStages * kFheRowPad;
constexpr uint32_t kOffFinW = kOffInvRowWs + kFheRowStages * kFheRowPad;
constexpr uint32_t kOffFinWs = kOffFinW + kFheN;
constexpr uint32_t kFheTableElems = kOffFinWs + kFheN;

static_assert(kFheTableElems == 548160, "表长度必须与 gen_fhe_ntt_io.py 一致");
static_assert(kFheN1 * kFheN2 == kFheN, "64×1024 必须盖住 N");
