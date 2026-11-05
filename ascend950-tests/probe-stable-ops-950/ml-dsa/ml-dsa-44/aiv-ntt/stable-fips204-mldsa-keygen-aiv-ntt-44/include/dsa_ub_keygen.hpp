/**
 * @file dsa_ub_keygen.hpp
 * @brief （历史）UB 驻留 KeyGen + 标量 NTT — 已不再作为 route=aiv-ntt 主路径。
 *
 * 现行入口 `aiv_mldsa_keygen_ub` 与 GM 一样走 `dsa_gm_keygen.hpp` + Gather 引擎。
 * 本头保留仅作对照归档；勿再 include 进默认核。
 */
#pragma once
#error "dsa_ub_keygen.hpp retired: use dsa_gm_keygen.hpp + aiv_ntt_engine (Gather). See aiv_mldsa_keygen_ub.cpp."
