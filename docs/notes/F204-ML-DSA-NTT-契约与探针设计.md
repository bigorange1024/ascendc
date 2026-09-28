# F204 ML-DSA NTT/INTT（C-DSA-NTT + 路线能力）

**CT**：`T-MLDSA-87-KEYGEN` · retrospective · **route=aiv-ntt**

---

## 实验路线锁（2026-09-25）

本轮 KeyGen **只基于 aiv-ntt**（减工程面）。  
`C-DSA-CUBE-NTT` 已抽离并可跑，**不进**本 T 的 Dep* / Missing。

---

## 资产（自包含抽离 · 禁链 thirdparty 运行时）

| 能力 | 探针 | 上游 provenance | 本 T |
|------|------|-----------------|------|
| `C-DSA-AIV-NTT` | `ascendc-tests/probe-f204-aiv-ntt-author/` | Drive `aiv-ntt` | **必选** |
| `C-DSA-AIV-INTT` | `ascendc-tests/probe-f204-aiv-ntt-intt-gather/` | Gather 逆布局 + 融合末乘 f | Sign 可替换原语 |
| `C-DSA-CUBE-NTT` | `ascendc-tests/probe-f204-cube-ntt-author/` | OpenI `cann-ntt` | 旁路保留 |
| （冻结） | `frozen/frozen-probe-f204-aiv-ntt/` | 本仓原位 CT | 非能力 |

各探针含 `SELF_CONTAINED.md`：核与 gen/compare 均 vendored。

---

## SIM 对照（2026-09-25 · Ascend910B4 · SIM_DIRECT=1 · seed=1 · batch=1）

| 实现 | Total tick | 正确性 | 本 T |
|------|------------|--------|------|
| aiv 抽离 | **≈14607** | PASS | **用** |
| cube 抽离 | **36138** | PASS | 不用 |
| 本仓改造（冻结） | 97584 | PASS | 否 |

---

## 修订

| 日期 | 变更 |
|------|------|
| 2026-09-28 | **Gather-INTT**：`probe-f204-aiv-ntt-intt-gather`；融 f 入末层 LUT；CPU+SIM PASS（tick≈16123）；见 [F204-ML-DSA-Gather-INTT-融合末乘实验.md](F204-ML-DSA-Gather-INTT-融合末乘实验.md) |
| 2026-09-28 | Sign S4：Device 嵌 author Gather **正向**；INTT 仍标量（author 无 INTT；原语探针另开） |
| 2026-09-25 | Drive aiv-ntt 入库；DSA 抽离；SIM 对照 |
| 2026-09-25 | 冻结本仓改造；`C-DSA-NTT` 仅第三方抽离 |
| 2026-09-25 | 抽离 cube；登记 `C-DSA-AIV-NTT` / `C-DSA-CUBE-NTT` |
| 2026-09-25 | 用户：KeyGen 实验锁 aiv；cube 旁路 |
