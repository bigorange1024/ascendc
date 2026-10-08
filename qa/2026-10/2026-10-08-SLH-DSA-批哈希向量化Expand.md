# 2026-10-08 — SLH-DSA 批哈希向量化 · Expand

关键字：**批哈希** · **C-SHAKE-XOF batch** · **SIM 优先** · `T-SLHDSA-SHAKE-VEC` · formal-method · RG · cannbot

## 命题

在标量 AscendC SLH（已 NPU 绿）上，把**彼此独立**的 SHAKE 收成一批，经已有 `C-SHAKE-XOF` 计算；**先 SIM** 证正确性与 tick，再议 NPU。非交付。

## 产物（Expand）

| 产物 | 路径 |
|------|------|
| 缺项/方法 | [`docs/notes/F205-SLH-DSA-SHAKE-向量化缺项与方法.md`](../../docs/notes/F205-SLH-DSA-SHAKE-向量化缺项与方法.md) |
| CT | [`docs/specs/closure-tables/T-SLHDSA-SHAKE-VEC.yaml`](../../docs/specs/closure-tables/T-SLHDSA-SHAKE-VEC.yaml) |
| 战役 RG | [`docs/rg-slhdsa-shake-vec.yaml`](../../docs/rg-slhdsa-shake-vec.yaml) · viz |
| 能力候选 | `graph.yaml`：`C-SLHDSA-SHAKE-SCALAR-DEVICE` … `SIGN-VEC-SIM` + `X-NO-BATCH-SERIAL-HASH-CHAIN` |

## MinimalFill / 实验序列

| 序 | 能力 | 实验 | 环境 |
|----|------|------|------|
| V0 | SCALAR-DEVICE | 基线登记（已有） | — |
| V1 | HASH-INDEP-SCHED | 切面笔记（已有） | — |
| **V2 队首** | **BATCH-BRIDGE** | **E1** 拼包↔batch XOF↔拆包 | **SIM** |
| V3 | WOTS-BATCH-SIM | E2/E3 | SIM |
| V4 | FORS-BATCH-SIM | E4 | SIM |
| V5 | SIGN-VEC-SIM | E5 | SIM（后置） |

砖块目录：`ascendc-tests/probe-f205-slhdsa-shake-hash-batch/`（**E1 Probe 已建且 CPU+SIM 绿**；见 [`2026-10-08-SLH-DSA-E1-Bridge-Probe.md`](2026-10-08-SLH-DSA-E1-Bridge-Probe.md)）。

## 门禁

- `permit=DENIED` · `next=Probe` · 队首已前移 `C-SLHDSA-WOTS-BATCH-SIM`（E1 Bridge `tests_ok`）
- `gamma_policy=retrospective` · 不升 Γ · 不写 examples/
- HiDevLab **已关机**；本阶段不跑 NPU

## 检查单（formal-method）

| 问 | 答 |
|----|-----|
| Missing 队首？ | `C-SLHDSA-SHAKE-BATCH-BRIDGE` |
| Forbidden？ | `X-NO-BATCH-SERIAL-HASH-CHAIN` 已登记；Hit=∅ |
| Next ∈ CT？ | Probe（队首 Bridge SIM） |
| 写码？ | Expand 未写核；Probe 仅 fill_whitelist |
