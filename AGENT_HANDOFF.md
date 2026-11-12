# AGENT_HANDOFF

**日期**：2026-11-12  
**分支**：`cursor/rg-opt-tech-per-op-910-950`（文档选型钉）  
**当日刀**：钉死 ML-DSA 单用例选型 — **主看 AIV / Cube 对照**（910B3 = 950PR）。

## ★ 工程遗留（用户钉）

| 优先级 | ID | 状态 |
|--------|-----|------|
| **P1** | **T-stable-on-950** | **评估已落** [`docs/notes/T-stable-on-950-适配与RegTensor评估.md`](docs/notes/T-stable-on-950-适配与RegTensor评估.md)：先 **R0 适配上机**；**RegTensor 非快改**（另 R1）。批处理树 ≠ stable。 |

## ★ 今日落地

| 项 | 状态 |
|----|------|
| ML-DSA 单用例选型 | **钉**：单 AIV 主 → shard 辅 → Cube 对照 |
| 写回 | by-route / `_910B3` / PERF-950 lean / `AGENTS.md` / INDEX |
| 依据 | 11-11 ExpandA 重测（910 + 950） |

纪要：[`qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)

## ★ 文档主线

**停**：方法论讲义。**按算法分篇**；**F205 最低**。

| 优先级 | ID | 状态 |
|--------|-----|------|
| P1 | **T-f203-opt-docs** | **已推 · 可续改细节** [`docs/notes/F203-ML-KEM-优化方法.pdf`](docs/notes/F203-ML-KEM-优化方法.pdf) |
| P1 | **T-f204-opt-docs** | 打开 · 宜同架构（未写）；选型已定 → 文内默认叙事跟 AIV |
| P2 | **T-f203-204-reuse-f205** | 短文未写 |
| P3 | **T-f205-impl-doc** | 最后做 |

真源：[`qa/TODO.md`](qa/TODO.md)。

## ★ 机时

文档阶段默认可关机；无新上机需求。
