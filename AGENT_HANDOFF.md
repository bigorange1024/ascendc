# AGENT_HANDOFF

**日期**：2026-11-02  
**分支**：`main`（by-route **§7** = stable `aiv-ntt-shard` · 旧 incubating 表7已归档）  
**机时**：CANNLab **910B3** 本轮已测完（stable `aiv-ntt-shard` 18/18）；HiDevLab **950PR** 已联机复验（**glibc 阻塞**）；两侧均**未**挂 keepalive。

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
- **HiDevLab 950PR**：`100.107.12.124` · Ascend950PR OK · Ubuntu **22.04 / glibc 2.35** · CANN 9.1。  
  - KEM `prepare-one encaps768` **PREPARED**；Host/`pqc.py test` **FAILED**：`GLIBC_2.38`（`__isoc23_strtol`）。**未进 NPU**。  
  - 无 docker；大包 rsync 经 SOCKS 不稳（勿空等）。纪要：[`qa/2026-11/2026-11-02-HiDevLab-950PR-批处理真机-glibc阻塞.md`](qa/2026-11/2026-11-02-HiDevLab-950PR-批处理真机-glibc阻塞.md)  
- 性能表：[`qa/pqc_operators_perf_by_route.md`](qa/pqc_operators_perf_by_route.md) **§7**；**旧 incubating 表7已归档** [`qa/2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md`](qa/2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)；源表入口 [`qa/pqc_operators_perf_910B3.md`](qa/pqc_operators_perf_910B3.md) 已指 §7。

## ★ 下一刀

1. 建议补 9 树 **CPU+SIM** 全量验收（本轮 NPU 单例 perf 已齐）。  
2. **950 解 Host/glibc**：换 Ubuntu≥24.04 / glibc≥2.38，或上游 22.04 重编 Host；然后再 `run-correctness-950pr.sh` + `run-perf-950pr.sh suite`。  
3. 文档债：T-f205-impl-doc / T-f203-204-reuse-f205（非本刀）。
