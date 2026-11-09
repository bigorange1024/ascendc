# RegTensor 单用例加速 · 战役知识库

> **配套**：[`rg-950-regtensor-single-op-实验过程设计.md`](rg-950-regtensor-single-op-实验过程设计.md) ·  
> 图谱 [`../specs/reasoning-graphs/rg-950-regtensor-single-op.yaml`](../specs/reasoning-graphs/rg-950-regtensor-single-op.yaml) ·  
> 平台 [`kb-pqc-opt-950PR.md`](kb-pqc-opt-950PR.md)  
> **纪律**：只收能指导下刀的机制/证伪/代价；失败优先；禁 ops/s 结案叙事。

---

## 0. 锁定契约（开刀前）

| ID | 断言 | 状态 |
|----|------|------|
| L0 | 目标 = MI=1 ΣTD 相对 stable-port ≥ **15%**；砖块 ≥ **30%** | 待用户确认 % |
| L1 | 载体 = Encaps-768 aiv-ntt；N_MAX=8 | 导演已拍 |
| L2 | 首刀积木 = Keccak/SHAKE permute VF | 导演已拍 |
| L3 | 禁 sed / 拆 MIX / Tag5T 首刀整换 / merge 批处理 / ops/s 结案 | active |

基线旁注（待 P0 重锁）：lean `835.54 µs`（`perf-lean-20261105T205059Z`）。

---

## 1. 继承的可用能力（不重复展开）

见平台 KB L0 + 图谱 `F-PORT-NO-JUMP` … `J-PICK-AIV-HASH-OR-SAMPLE`。  
批处理 `*_vf.hpp`：**参照实现**，非本树源码。

---

## 2. 实验台账（每刀一行）

| TASK | 结果 | 砖块 Δ% | e2e Δ% | 机制结论（一句） | 图谱节点 |
|------|------|--------:|-------:|------------------|----------|
| R1-E00 | — | — | — | （待开） | — |

---

## 3. 证伪 / 禁复验（滚动）

| ID | 内容 | 来源 |
|----|------|------|
| X0 | 纯标量 SHA3 微优化当 R1 期望 e2e 大涨 | SHA3 R4 史 |
| X1 | sed LocalTensor→RegTensor | T-stable-on-950 |
| X2 | 用批处理 ops/s 证明单用例成功 | K-950-REJECT-MIX-METRICS |

---

## 4. 开放假设

| ID | 假设 | 状态 |
|----|------|------|
| H1 | Keccak VF 砖块可达 ≥30% | open |
| H2 | 砖块收益可穿透 Encaps-768 e2e ≥15% | open |
| H3 | 若 H2 假，basemul VF 可补占比 | open |
