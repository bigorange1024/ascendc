# AGENT_HANDOFF

**日期**：2026-11-05  
**分支 / 封版**：**`main`** · tag **`v2.0`**；`v1.0` 不改写。  
**文档 tip**：F203 优化文已推（分章 + TikZ + 伪代码）；细节可续改。

## ★ 工程遗留（用户钉）

| 优先级 | ID | 状态 |
|--------|-----|------|
| **P1** | **T-stable-on-950** | **评估已落** [`docs/notes/T-stable-on-950-适配与RegTensor评估.md`](docs/notes/T-stable-on-950-适配与RegTensor评估.md)：先 **R0 适配上机**；**RegTensor 非快改**（另 R1）。批处理树 ≠ stable。 |

## ★ 文档主线

**停**：方法论讲义。**按算法分篇**；**F205 最低**。

| 优先级 | ID | 状态 |
|--------|-----|------|
| P1 | **T-f203-opt-docs** | **已推 · 可续改细节** [`docs/notes/F203-ML-KEM-优化方法.pdf`](docs/notes/F203-ML-KEM-优化方法.pdf) |
| P1 | **T-f204-opt-docs** | 打开 · 宜同架构（未写） |
| P2 | **T-f203-204-reuse-f205** | 短文未写 |
| P3 | **T-f205-impl-doc** | 最后做 |

真源：[`qa/TODO.md`](qa/TODO.md)。

## ★ 机时

950PR / 910B3：文档阶段默认可关机；**T-stable-on-950** 开工时再开 950PR（CANN 9.1）。
