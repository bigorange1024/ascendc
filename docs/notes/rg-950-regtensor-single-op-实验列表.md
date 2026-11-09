# RegTensor / Encaps 单用例加速 · 实验列表（定稿）

| 项 | 内容 |
|----|------|
| **例子** | **ML-KEM-768 · aiv-ntt · Encaps · MI=1 · 单 AIV** |
| **路径** | `ascend950-tests/probe-stable-ops-950/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k3` |
| **目标** | e2e ΣTD 相对改前 **≥ 10%**；关键砖块/热段 **≥ 20%** |
| **N_MAX** | **8**（改码刀；**B00 / P3 不占刀**） |
| **过程设计** | [`rg-950-regtensor-single-op-实验过程设计.md`](rg-950-regtensor-single-op-实验过程设计.md)（通信协议仍适用；目标%以本表为准） |
| **导演** | Experimental Director · 每刀后刷新 KB+图谱，再按最新状态排下一刀 |
| **战役 KB** | [`rg-950-regtensor-single-op-kb.md`](rg-950-regtensor-single-op-kb.md)（人话、精炼；禁堆冗余） |
| **刷新** | 2026-11-09 · **P3-S STOP_SUCCESS**（e2e≈+31%；basemul 砖块≈+93%） |
| **结案** | ΣTD₀=834.602 → ≈573 µs；`R_U_BASEMUL_VF=1`；见战役 KB |

基线旁注：史 lean 835.54 µs；**B00 锁定 ΣTD₀=834.602 µs**。

---

## 1. 三条路线

| 路线 | 思路 | 何时走 |
|------|------|--------|
| **B** Bottleneck-first | 先剖面归因，再对最大墙做**最小改动**优化（可不先上 RegTensor） | **默认入口** |
| **R** RegTensor/VF | Keccak VF → SampleNTT 挂接 → 可选 basemul VF | B 指明哈希/向量墙，或 B 手段不够 |
| **H** Scalar/Pipe | 单 AIV 内标量等待、多余 PipeBarrier、控制流壳（**禁拆** CrossCore MIX） | 剖面显示 scalar_wait / 同步壳重 |

不预先绑死只走 RegTensor：多方向并行规划，按实验结果剪枝。

---

## 2. 实验列表（输入 · 预期 · 分支）

步骤细节开刀时由主控起草、导演认可后再上机。

| ID | 路线 | 输入 | 预期结果 | 成功 → | 失败 → |
|----|------|------|----------|--------|--------|
| **B00** | B | 载体 Encaps-768 aiv；MI=1；lean ΣTD + 可复现剖面/分段 | 锁定 ΣTD₀；热段排序（哈希 / NTT·basemul / codec / scalar壳） | **B01** | BLOCKED→用户 |
| **B01** | B | B00 归因 + 当前最大墙（非 VF 或最小改动） | 该段 brick≥20%，**或**书面结论「非 RegTensor 不够」 | e2e≥10%→**P3-S**；brick 够 e2e 不足→**B02**；须 VF→**R01**；scalar/Pipe→**H01** | **B01b** 一次；再失败按归因切 **R01**/**H01** |
| **B01b** | B | B01 同墙、手段收紧 | 同 B01 | 同 B01 成功分支 | **R01** 或 **H01** |
| **B02** | B | B01 已达 brick、e2e&lt;10% | 第二热段优化；冲 e2e 10% | e2e≥10%→**P3-S**；哈希墙大→**R01**；scalar→**H01** | 优先 **R01** |
| **R01** | R | 哈希墙结论；Keccak/SHAKE VF 砖块探针 | brick≥20% + 功能 PASS | **R02** | **R01b**；再失败→**R03** 或 **H01** |
| **R01b** | R | R01 失败点收紧 | brick≥20% | **R02** | **R03** 或 **H01** |
| **R02** | R | R01 核挂 SampleNTT/Encaps（3510 旁路） | 功能 PASS；e2e 冲 ≥10% | e2e≥10%→**P3-S**；不足→**R04** 或 **H01** | 回退旁路；**R03** 或 **B02** |
| **R03** | R | basemul VF 砖块 | brick≥20% | **R04** | **H01** 或 **B02** |
| **R04** | R | R01（±R03）组合挂接 | e2e≥10% 且 brick 不塌 | **P3-S** | **H01** 或近 N_MAX→**P3-X** |
| **H01** | H | 标量等待 / 多余 Pipe / 控制流壳 | 段耗时↓；e2e 正收益 | e2e≥10%→**P3-S**；部分涨→**H02** 或回 R/B | 证伪 H→回未走完的 R/B |
| **H02** | H | H01 之上再收一处 | e2e≥10% | **P3-S** | **P3-X** 或仅剩 R/B |
| **P3-S** | — | 终态 + ΣTD₁ + 砖块证据 | STOP_SUCCESS | 刷 KB/RG · **停** | 补测 |
| **P3-X** | — | 刀尽/手段尽 | STOP_EXHAUSTED | 刷 KB/RG · **停** | — |

**占刀**：B01、B01b、B02、R01、R01b、R02、R03、R04、H01、H02（≤8，导演剪枝）。  
**不占刀**：B00、P3-\*。

### 分支简图

```text
B00 → B01 ┬ e2e≥10% ──────────────────────────► P3-S
          ├ brick够 · e2e不足 ─► B02 ┬─────────► P3-S
          │                         ├ R01 …
          │                         └ H01 …
          ├ 「须 VF」───────────────► R01 → R02 ┬► P3-S
          │                    R01失败 → R03 → R04 → P3-S|X
          └ 「scalar/Pipe」─────────► H01 → H02 → P3-S|X
刀尽 / 分支空 ──► P3-X
```

---

## 3. 角色节奏（重申）

```text
导演读最新 KB + 图谱
  → 发实验 ID
  → 主控起草该刀步骤（TASK 细化）
  → 导演认可
  → 主控上机 + FEEDBACK
  → 导演（或委托主控）刷新 KB + 图谱（失败优先、人话精炼）
  → 导演再读最新 KB/图谱，按分支定下一 ID（或 STOP）
```

**硬锁**：没有刷新完 KB/图谱，不得发下一刀。KB 写给人与 Agent 都能扫读的句子，短、准、少表套表。  
**开卡后第一动作**：B00（不要跳过 B 直接 R01）。

---

## 4. 禁令（结案与手段）

- sed LocalTensor→RegTensor  
- 拆 MIX / 首刀整换 Tag5T  
- 用批处理 ops/s 或满核 56 证明单用例成功  
- merge 批处理树进 probe-stable  
