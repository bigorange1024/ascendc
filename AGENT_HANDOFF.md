# AGENT_HANDOFF

**日期**：2026-11-02  
**分支**：`main`  
**机时**：CANNLab **910B3** stable `aiv-ntt-shard` 18/18 已写回；HiDevLab **950PR** 正确性 **36/36** + 性能 **suite-all 144/144** 已写回 → **可关机**。

## ★ 锁定决策（2026-11-02）· ML-DSA stable 多核单用例目录

| 项 | 钉死内容 |
|----|----------|
| **范围** | **仅 ML-DSA**（44/65/87）；**ML-KEM 不做** stable 多核单用例目录 |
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
- **HiDevLab 950PR**：`100.107.12.124` · Ascend950PR · CANN 9.1 · Host glibc235 rebind  
  - 正确性 **36/36**（stamp `20261102-090013`）。  
  - 性能 **suite-all 144/144 PASS**（stamp `20261102-101604`；W=3/I=10；≈18 min）。  
    - ML-KEM：keygen/encaps/decaps × 512/768/1024 × batch  
    - ML-DSA：keygen/sign/verify × 44/65/87 × batch  
  - 18 行主表：[`ascend950-tests/PERF-950PR-2026-11-02.md`](ascend950-tests/PERF-950PR-2026-11-02.md)  
  - 产物：`/opt/cursor/artifacts/hidevlab-950pr-perf-suite-all-20261102-101604/`  
  - vs 第三方 `results.csv` 同 batch 比率 ≈ **0.96–1.07**。  
  - **禁止**把 950 数填进 by-route 910 表；**未** keepalive。  
- 性能表：[`qa/pqc_operators_perf_by_route.md`](qa/pqc_operators_perf_by_route.md) **§7**（910B3）；950 → PERF 上文。

## ★ 下一刀

1. 建议补 9 树 **CPU+SIM** 全量验收（本轮 NPU 单例 / 950 批处理已齐）。  
2. 文档债：T-f205-impl-doc / T-f203-204-reuse-f205（非本刀）。  
3. 950PR 机时可 **关机**；再开仅扩扫/复测/换镜像。
