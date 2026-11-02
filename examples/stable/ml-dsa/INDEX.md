# ml-dsa — stable

上级：[../INDEX.md](../INDEX.md)

| 参数组 | 路径 | aiv-ntt | cube-ntt | aiv-ntt-shard |
|--------|------|---------|----------|---------------|
| ML-DSA-44 | [ml-dsa-44/](ml-dsa-44/INDEX.md) | stable | **CPU+SIM PASS（2026-10-07）** | **已建树** · **910B3 NPU 18/18**（2026-11-02） |
| ML-DSA-65 | [ml-dsa-65/](ml-dsa-65/INDEX.md) | stable | **CPU+SIM PASS（2026-10-07）** | **已建树** · **910B3 NPU 18/18**（2026-11-02） |
| ML-DSA-87 | [ml-dsa-87/](ml-dsa-87/INDEX.md) | stable | **CPU+SIM PASS（2026-10-07）** | **已建树** · **910B3 NPU 18/18**（2026-11-02） |

**多核单用例布局（2026-11-02 钉死 · 已实施）**：不走 SLH 同目录双模宏；每参数组 sibling **`aiv-ntt-shard/`**，叶名沿用 incubating `*-row-shard` / `*-a-shard`。**KEM Â 不做** stable 同款目录。详 [`qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md`](../../../qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md)。既有 `aiv-ntt/` / `cube-ntt/` **未改业务码**。

**晋级计划**：[docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md](../../../docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md)  
**CPU+SIM 矩阵**：[`qa/artifacts/2026-10-07-mldsa-cube-stable-cpu-sim/`](../../../qa/artifacts/2026-10-07-mldsa-cube-stable-cpu-sim/) · **24/24 PASS**（cube）；`aiv-ntt-shard` 建议另补 CPU/SIM。  
**NPU**：`aiv-ntt-shard` 单例分片见 by-route **[§7](../../../qa/pqc_operators_perf_by_route.md#7-ml-dsa--aiv-ntt-shard-stable)**（910B3 · 18/18 · 唯一分片栏）；**旧 incubating 表7已归档** → [`qa/2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md`](../../../qa/2026-11/2026-11-02-MLDSA-incubating-a-shard-表7归档.md)；满核仍见 [`qa/pqc_operators_perf_910B3.md`](../../../qa/pqc_operators_perf_910B3.md) §5.1。

更新：2026-11-02（`aiv-ntt-shard` 九树 + CANNLab 910B3 NPU 复采）
