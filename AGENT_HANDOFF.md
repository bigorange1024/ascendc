# AGENT_HANDOFF

**日期**：2026-11-02  
**分支**：`main`（by-route **§7** = stable `aiv-ntt-shard` · 旧 incubating 表7已归档）  
**机时**：CANNLab **910B3** stable `aiv-ntt-shard` 18/18 已写回；HiDevLab **950PR** Host rebind 后 **correctness 36/36 + perf suite 24/24 PASS**；两侧均**未**挂 keepalive。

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
- **HiDevLab 950PR**：`100.107.12.124` · Ascend950PR OK · Ubuntu **22.04 / glibc 2.35** · CANN 9.1 · Host rebind max **GLIBC_2.34**。  
  - **正确性** `run-correctness-950pr.sh all`：**36/36 PASS**（KEM 18 + DSA 18；B=8/56）。  
  - **性能** `run-perf-950pr.sh suite`：**24/24 PASS**。  
    - Encaps768 峰值 ≈**1.61e6 ops/s** @ B=3584（B=8 ≈374 µs）  
    - Sign65 峰值 ≈**1.71e5 ops/s** @ B=4096（B=8 ≈766 µs）  
    - Verify65 峰值 ≈**5.81e5 ops/s** @ B=1792（B=8 ≈244 µs）  
  - 产物：`/opt/cursor/artifacts/hidevlab-950pr-{correctness,perf}-20261102-*` · 摘要 `hidevlab-950pr-matrix-summary-zh.md`  
  - 纪要：[`qa/2026-11/2026-11-02-HiDevLab-950PR-批处理真机-glibc阻塞.md`](qa/2026-11/2026-11-02-HiDevLab-950PR-批处理真机-glibc阻塞.md)  
- 性能表：[`qa/pqc_operators_perf_by_route.md`](qa/pqc_operators_perf_by_route.md) **§7**（910B3）；**950 数字尚未入 by-route**（须确认口径）。

## ★ 下一刀

1. （可选）950 数字写入 by-route 新栏 / 扩 perf 到其它 flow·参数组。  
2. 建议补 9 树 **CPU+SIM** 全量验收（本轮 NPU 单例 perf 已齐）。  
3. 文档债：T-f205-impl-doc / T-f203-204-reuse-f205（非本刀）。
