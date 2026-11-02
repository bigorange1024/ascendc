# AGENT_HANDOFF

**日期**：2026-11-02  
**分支**：见当前检出（950PR suite-all 工具扩扫）  
**机时**：CANNLab **910B3** stable `aiv-ntt-shard` 18/18 已写回；HiDevLab **950PR** 正确性 **36/36** 已写回；perf **窄扫**曾 24/24，但相对用户「全部算子都要测性能」**不完整** → 需 **重新 READY** 跑 `suite-all`。

## ★ 锁定决策（2026-11-02）· ML-DSA stable 多核单用例目录

| 项 | 钉死内容 |
|----|----------|
| **范围** | **仅 ML-DSA**（44/65/87）；**ML-KEM Â 不做** stable 多核单用例目录 |
| **布局** | 每参数组 sibling **`aiv-ntt-shard/`**（非 SLH 同目录双模） |
| **叶子** | `stable-…-{keygen-…-row-shard,sign-…-a-shard,verify-…-a-shard}` |
| **状态** | 9 树 + by-route **§7** 数字已在 `main`；交叉链补 `_910B3` / `aiv-ntt-shard/INDEX` |
| **脚本** | `SHARD_TREE=stable`（默认）· `incubating` 对照；`scripts/cannlab/sync_then_run_from_agent.sh dsa-shard` |
| **纪要** | [`qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md`](qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md) |

**表 7 主栏 `T_pipe`@16（µs · 910B3）**：KG 978/994/1094 · Sign 2873/2151/2682 · Ver 1329/1679/2045。  
产物：`/opt/cursor/artifacts/mldsa_stable_aiv_ntt_shard_910b3_20261102T062402Z/`  
核对：与 SUMMARY/results.tsv **一致**。**旧 incubating 表7已归档** → [`qa/2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md`](qa/2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)。

## ★ 现行真相

- **隔离**：950 ↔ 910 **勿混**。950 在 [`ascend950-tests/`](ascend950-tests/INDEX.md)。  
- **CANNLab 910B3**：`cannlab-npu` / `100.102.255.27` · stable `aiv-ntt-shard` **18/18** → by-route **§7**（DSA 分片唯一交付栏）。  
- **HiDevLab 950PR**：`100.107.12.124`  
  - 正确性 **36/36** 已落盘。  
  - 性能：**须全算子** — `bash scripts/ascend950/run-perf-950pr.sh suite-all`（默认/`suite` 同义）。  
    - ML-KEM：keygen/encaps/decaps × 512/768/1024 × batch  
    - ML-DSA：keygen/sign/verify × 44/65/87 × batch  
  - 旧窄扫（encaps768+sign65+verify65）现为 `suite-smoke`/`suite-mid`；曾 **24/24**，**不算**全算子验收。  
  - 机曾由用户关机；**下一刀需用户重新 READY / 开机** 再跑 suite-all，写回 [`PERF-950PR-2026-11-02.md`](ascend950-tests/PERF-950PR-2026-11-02.md)。  
  - **禁止**把 950 数填进 by-route 910 表。  
- 性能表：[`qa/pqc_operators_perf_by_route.md`](qa/pqc_operators_perf_by_route.md) **§7**（910B3）；950 → [`ascend950-tests/PERF-950PR-2026-11-02.md`](ascend950-tests/PERF-950PR-2026-11-02.md)。  
- **950 vs cuPQC@H100**：[`ascend950-tests/COMPARE-950PR-vs-cuPQC-H100.md`](ascend950-tests/COMPARE-950PR-vs-cuPQC-H100.md)（950PR×1 实测 + ×8 NPU 估 vs **1× H100 整卡**；**禁止** ×8 H100 / 禁止「H100 也是 8 卡」；**非** 910 表）。

## ★ 下一刀

1. **P0**：用户重新 READY HiDevLab 950PR → sync 脚本 → `run-perf-950pr.sh suite-all` → 拉回 → 写 PERF 18 行主表（并可刷新 COMPARE 附录）。  
2. 建议补 9 树 **CPU+SIM** 全量验收（本轮 NPU 单例 perf 已齐）。  
3. 文档债：T-f205-impl-doc / T-f203-204-reuse-f205（非本刀）。
