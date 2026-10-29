# 2026-10-29 · SLH 1-launch 表回滚 Task Duration

关键字：**表 7.1/7.2/8.1/8.2** · **表 7.3 单核列** · **1-launch 实现** · Task Duration / ΣTD · T_io 旁注

## 决定

对 **默认 1-launch、无 `SLH_*_SHARD`** 路径，算子性能主栏改回 **lean `op_summary` Task Duration（ΣTD）**；**表格描述强调是 1-launch 实现**；**T_io 保留旁列/旁注**。

| 表 | 主栏 | 说明 |
|----|------|------|
| **7.1 / 8.1** | ΣTD | N×K=1；η/吞吐按 ΣTD；T_io 旁列；描述写明 1-launch |
| **7.2 / 8.2** | ΣTD | Batch K=1/8；吞吐比 `8·ΣTD(K=1)/ΣTD(K=8)`；T_io 旁列；1-launch |
| **7.3 单核列** | ΣTD | 同源表 7.4/8.3「NPU ON ΣTD」；列标题标明 1-launch |
| **7.3 旧编排/图列** | **仍 T_io** | SHARD 多段，不可改 ΣTD |

「单核→旧」因此是跨口径量级（ΣTD / 分片 T_io）；严谨端到端只比旧编排↔图。

## 数据源

- 7.1/8.1/7.2/8.2：`pending_tio_20261026T083702Z` TSV 的 `task_dur_us`（`ops_per_s` / `eta_vs_N1` / `ratio_k8_over_k1` 已按 ΣTD 重算；`tio_us`/`launches=1` 未改）
- 7.3 单核：表 7.4/8.3 ON ΣTD（与 10-22 单核 T_io 不同采次，近但非同一戳）

## 非本波

- 未重跑 NPU；未改分片/图列数字；未改 KEM/DSA。
