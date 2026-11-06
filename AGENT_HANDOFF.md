# AGENT_HANDOFF

**日期**：2026-11-06  
**分支 / 封版**：**`main`** · tag **`v2.0`**；`v1.0` 不改写。  
**当日刀**：950PR 跨 launch GM 可见性 — verify a-shard + keygen POLY（对齐 sign `3adcc3de`）。

## ★ 工程遗留（用户钉）

| 优先级 | ID | 状态 |
|--------|-----|------|
| **P1** | **T-stable-on-950** | **评估已落** [`docs/notes/T-stable-on-950-适配与RegTensor评估.md`](docs/notes/T-stable-on-950-适配与RegTensor评估.md)：先 **R0 适配上机**；**RegTensor 非快改**（另 R1）。批处理树 ≠ stable。 |

## ★ 今日落地（950PR GM 可见性）

| 项 | 状态 |
|----|------|
| Sign a-shard | 已修（`3adcc3de`） |
| Verify a-shard 44/65/87 | **本机已修并 HiDevLab NPU PASS**（`A_SHARD=1` · MI=16 + MI=1 spot） |
| Keygen POLY 44/65/87 | **本机已修并 HiDevLab NPU PASS**（`POLY+PREP` · MI=16） |
| 推送 | **用户要求勿 push**；仅本地 commit |

纪要：[`qa/2026-11/2026-11-06-950PR跨launch-GM可见性-verify与keygen.md`](qa/2026-11/2026-11-06-950PR跨launch-GM可见性-verify与keygen.md)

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

950PR（HiDevLab `100.107.12.124`）今日已用于本刀验收；文档阶段默认可关机。
