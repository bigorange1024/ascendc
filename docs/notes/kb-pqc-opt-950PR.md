# PQC 优化实现知识库 · Ascend950PR

> **读者**：要在 950 上做 PQC **单核继续加速**（或判断「满核变快 ≠ 单核优化」）的人与 Agent。  
> **机读**：[`docs/specs/opt-knowledge/kb-pqc-opt-950PR.yaml`](../specs/opt-knowledge/kb-pqc-opt-950PR.yaml)  
> **继承**：[`kb-pqc-opt-910B3.md`](kb-pqc-opt-910B3.md) · [`kb-pqc-opt-910B3.yaml`](../specs/opt-knowledge/kb-pqc-opt-910B3.yaml)  
> **算子图**：[`docs/specs/reasoning-graphs/INDEX.md`](../specs/reasoning-graphs/INDEX.md)（`*-950`）  
> **边界文**：[`T-stable-on-950-适配与RegTensor评估.md`](T-stable-on-950-适配与RegTensor评估.md)

---

## 0. 怎么用（单核加速专用）

```text
1. 先读 K-950-PORT-NO-SINGLE-CORE-JUMP（适配 ≠ 加速）
2. 确认问题落在哪条叉：stable-port（维持）还是 batch-vf（跃迁）
3. 只有 batch-vf / R1 链上的 L3 问题可立项单核加速
4. 验收口径：MI=1 ΣTD（禁 ops/s、禁满核核数增益冒充）
```

| 你要做的事 | 先读 |
|------------|------|
| 解释「Encaps-950 图为何仍是底层能力」 | §1：继承 910 L0，未换编程模型 |
| 研究单核如何继续加速 | §3 L3 开放问题 → `K-950-NEXT-DEFAULT` |
| 把批处理峰值写进 stable 叙事 | **禁止** → `K-950-REJECT-MIX-METRICS` |
| 查满核 56/28 | §2.1；那是并行度，不是单核算法 |

### 0.1 与旧知识的结合方式

| 来源 | 950 KB 中的角色 |
|------|-----------------|
| 910 优化 KB / `*-910` RG | **L0 继承**：底层优化能力 |
| `T-stable-on-950-*` | **分叉公理** + R0/R1/R2/R3 |
| `PERF-950PR-probe-stable-ops-lean` | stable-port 同级证据 |
| `PERF-950PR-2026-11-02` / batch 树 | batch-vf 证据（ops/s） |
| `GATE_950` / GM 可见性 | 约束 shard，**非**加速手段 |
| hang / 假绿 / SIM session KB | **不进**本库（除非已是硬禁且约束 VF 融合） |

---

## 1. L0 · 继承的底层优化能力（为何图谱看起来「底层很多」）

950 stable 图上仍挂 Tag5T、UB、短 CrossCore、SampleNTT…——因为 **R0 移植没有改编程模型**。这些是已验证优化能力，不是「还没优化」。

| ID | 断言 |
|----|------|
| `K-950-INHERIT-910-STACK` | 继承 910 栈；零 RegTensor |
| `K-950-PORT-PARITY` | MI=1 ≈ 910（KEM≈0.99× / DSA≈1.07× / SLH≈1.04×） |
| `K-950-PORT-NO-SINGLE-CORE-JUMP` | **适配不会带来单核代差** |
| `K-950-SYNC-BANS-STILL` | 融合仍受短 CrossCore 约束 |

**推理**：若目标是「单核相对今天的 stable-port 再加速」，**不能**在 L0 上原地打转；必须进入 §2.2 batch-vf。

---

## 2. L1 · 平台分叉

### 2.1 共享

| ID | 断言 |
|----|------|
| `K-950-TOPO-56-28` | 满核 56 AIV / 28 Cube；≠ 单核变快 |
| `K-950-METRIC-SPLIT` | ΣTD/T_pipe ↔ ops/s 分表；禁填 910 表 |
| `K-950-FORK-AXIOM` | stable-port / batch-vf **必须分叉记账** |
| `K-950-GM-GATE` | 跨 launch GM 可见性 = 正确性，≠ 吞吐优化 |

### 2.2 batch-vf（单核跃迁所在）

| ID | 断言 |
|----|------|
| `K-950-REGTENSOR-MODEL` | VF/寄存器 SIMD ≠ LocalTensor 换名；NTT 映射常不同于 Tag5T |
| `K-950-BATCH-HOST` | independent_batch + tiling；口径 ops/s |
| `K-950-VF-IS-REWRITE` | 提速 = 积木重写+对拍，不是补丁 |

---

## 3. L3 · 单核继续加速：推理入口

### 3.1 开放问题（有界）

| ID | 问题 | 回答它需要什么证据 |
|----|------|-------------------|
| `K-950-Q-WHICH-BRICK-R1` | 先 VF 哪块积木？ | 前后 MI=1 ΣTD + 主导段画像 |
| `K-950-Q-VF-VS-BATCH-ONLY` | MI=1 能否赢，还是只大 B 赢？ | 同积木 ΣTD vs ops/s 对照 |
| `K-950-Q-DUAL-BACKEND` | R2 接口如何切、不 merge 批处理树？ | 接口草图 + 对拍边界 |
| `K-950-Q-DSA-SLH-R1` | DSA/SLH 在 GM_GATE 下是否值得 R1？ | 探针设计 + ΣTD |

### 3.2 默认决策 · 已推出的 R1 试点序（2026-11-07 推理）

**图谱**：[`rg-950-regtensor-single-op.yaml`](../specs/reasoning-graphs/rg-950-regtensor-single-op.yaml) · viz `rg-950-regtensor-single-op.viz.html`

| ID | 结论 |
|----|------|
| `K-950-J-R1-HASH-SAMPLE-FIRST` | 第一刀 = **AIV 哈希/采样 VF**（Keccak/SHAKE 或 SampleNTT XOF）；**不做**首刀 Tag5T→寄存器蝶形 |
| `K-950-D-R1-PILOT-ORDER` | 载体 aiv-ntt 单用例 → ① 哈希/XOF → ② 必要时 basemul VF；验收 **MI=1 ΣTD** |
| `K-950-NEXT-DEFAULT` | 仍禁止全仓重写；与上表一致 |

推理链：

```text
PORT-NO-JUMP → FORK-AXIOM → VF-IS-REWRITE
  ∧（瓶颈：非 Cube 填满；SampleNTT=SHAKE 墙；R4 不拉动 e2e）
  → J-R1-HASH-SAMPLE-FIRST
  → D-R1-PILOT-ORDER
```

仍开放（要实验）：`Q-HASH-OR-SAMPLE-FIRST`（导演默认先 Keccak VF）· `K-950-Q-VF-VS-BATCH-ONLY`（MI=1 是否真赢）。

**实验闭环（规划已定）**：见 [`rg-950-regtensor-single-op-实验过程设计.md`](rg-950-regtensor-single-op-实验过程设计.md)（TARGET 15%/砖块 30%/N_MAX=8 · TASK/FEEDBACK · 导演 subagent）。

### 3.3 非法推理（无用）

| 错误说法 | 触犯 |
|----------|------|
| 「已经上 950 了所以单核该更快」 | `K-950-PORT-NO-SINGLE-CORE-JUMP` |
| 「满核 56 路更高所以单核优化成功」 | `K-950-TOPO-56-28` + `K-950-REJECT-MIX-METRICS` |
| 「批处理 ops/s 证明 stable Encaps 变快」 | `K-950-METRIC-SPLIT` |
| 「把 LocalTensor 换成 RegTensor 就行」 | `K-950-REJECT-SED-REGTENSOR` |

---

## 4. L2 · 算子（stable-port）

| ID | 规则 |
|----|------|
| `K-950-OP-INHERIT-ROUTE` | 路线选型同 910；画像差 ≠ VF 收益 |
| `K-950-OP-DSA-SLH-PORT` | DSA/SLH 继承技术；单核无代差预期 |
| `K-950-OP-DSA-AIV-FIRST` | **单用例主看 AIV**；shard 辅助；Cube 对照（与 910 同钉） |

算子细链见对应 `rg-*-950.yaml`（底层能力节点 = §1 继承，分叉节点 = §2–§3）。

---

## 5. 明确拒绝

| ID | 拒绝 |
|----|------|
| `K-950-REJECT-SED-REGTENSOR` | 全仓自动迁移 / 拆握手赌 VF |
| `K-950-REJECT-MIX-METRICS` | ops/s 或满核增益冒充单核收益 |

---

## 6. 维护

- 新优化结论：先落算子 RG 或技术总结，再登记 `K-950-*`。  
- 回答了 L3 `question`：改 `status`，补 `evidence`，必要时升为 `fact/inference` 并写清 `enables`。  
- 与 910 KB 冲突时：950 分叉条目优先；继承条目改 910 KB 并同步 `K-950-INHERIT-*`。
