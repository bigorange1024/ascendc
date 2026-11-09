# Encaps-768 单 AIV 加速 · 战役知识库

> **读法**：人话写清「现在知道什么、试过什么、下一步该信什么」。每刀后导演刷新本库与图谱再排刀。  
> **列表**：[`rg-950-regtensor-single-op-实验列表.md`](rg-950-regtensor-single-op-实验列表.md)  
> **图谱**：[`../specs/reasoning-graphs/rg-950-regtensor-single-op.yaml`](../specs/reasoning-graphs/rg-950-regtensor-single-op.yaml)

**刷新**：2026-11-09 · **B01 完成**（切开 + 书面切路；未报 brick≥20%）

---

## 现在在做什么

例子：Encaps-768 · aiv-ntt · MI=1 · 单 AIV。目标 e2e≥**10%** / 砖块≥**20%**。  
**ΣTD₀=834.602 µs**（B00）。B01 已切开算法段；最大墙是 **û 路径（basemul+INTT+pack）≈53%**，哈希合计≈30%。  
本刀**无**达标的非 VF 真改动 → 书面 **need_VF**（导演应切 R，优先对准 û/basemul，其次哈希）。

---

## 验收与禁令（短）

| 要 | 不要 |
|----|------|
| MI=1 ΣTD；砖块+e2e 双看 | ops/s / 满核冒充；探针差分冒充 brick≥20% |
| CUT=0 且 VERIFY=1 才谈 e2e | sed；拆 MIX；首刀 Tag5T；merge 批处理 |

---

## 实验台账

| 刀 | 做了什么 | 结果（人话） | 对下一刀 |
|----|----------|--------------|----------|
| B00 | lean smoke | ΣTD₀=834.602；scalar_ratio≈96%；算法段当时不可分 | → B01 |
| **B01** | `B01_PROBE_CUT` 早退差分 + CUT=0 VERIFY PASS | 见下表；**书面 need_VF**（û 最大）；未做非 VF 真改动 | → 导演切 **R03**（basemul）或 **R01**（哈希） |

占刀：1 / 8。

### B01 切开表（µs；Tfull=835.035，CUT=0 VERIFY=1）

| 段 | Δ | µs |占 Tfull |
|----|---|-----:|--------:|
| FO+CBD（含 init 壳；无独立 launch 壳） | ≈T1 | 87.8 | 10.5% |
| SampleNTT×9 | T2−T1 | 162.8 | 19.5% |
| ByteDecode₁₂ | T3−T2 | 4.7 | 0.6% |
| FwdNtt(y)×3 | T4−T3 | 12.8 | 1.5% |
| **û：basemul+INTT+pack（含 Fix-D1 预热）** | **T5−T4** | **441.4** | **52.9%** |
| v：basemul+INTT+μ+pack | Tfull−T5 | 125.6 | 15.0% |

归并：哈希（FO+Sample）≈**30%**；NTT/basemul/pack（Fwd+û+v）≈**69%**（pack 未从算术拆净）；纯 ByteDecode 可忽略。

证据：`runs/b01-probe-20261109T/` · `/opt/cursor/artifacts/b01-probe-20261109T/`。

---

## 已证伪 / 禁复验

| 条目 | 为何 |
|------|------|
| 「最大算法墙一定是哈希/SampleNTT」 | B01：û 路径 52.9% > 哈希 30% |
| 探针差分 = brick≥20% | 导演钉死：不算 |
| 指望不切开就上 R01 | B00/B01 已证明必须先归因 |

---

## 仍开放

| 判断 | 状态 |
|------|------|
| û 内 Fix-D1 预热 vs 真 basemul/INTT/pack 各多少 | 未再切；非 VF 难动（去预热会错 û[0]） |
| basemul VF 砖块能否 ≥20% 并穿透 e2e≥10% | 待 R03 |
| Keccak VF 对 30% 哈希墙的穿透 | 待 R01（次优先） |

---

## 导演下一刀提示

- B01 `alt_accept`：**need_VF**；最大墙 **û/basemul**，不是哈希。  
- 列表字面 B01→R01；**建议 RETARGET → R03**（basemul VF），R01 作第二候选。  
- 生产路径：远端/源码 `B01_PROBE_CUT=0`。
