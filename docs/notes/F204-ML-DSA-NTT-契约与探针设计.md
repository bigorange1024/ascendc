# F204 ML-DSA NTT/INTT（C-DSA-NTT + 路线能力）

**CT**：`T-MLDSA-87-KEYGEN` · retrospective  

---

## 资产（自包含抽离 · 禁链 thirdparty 运行时）

| 能力 | 探针 | 上游 provenance | 说明 |
|------|------|-----------------|------|
| `C-DSA-AIV-NTT` | `ascendc-tests/probe-f204-aiv-ntt-author/` | Drive `aiv-ntt` | Gather + MlDsaFold23 lazy |
| `C-DSA-CUBE-NTT` | `ascendc-tests/probe-f204-cube-ntt-author/` | OpenI `cann-ntt` | Cube/MIX · 3-digit BAT |
| （冻结） | `frozen/frozen-probe-f204-aiv-ntt/` | 本仓原位 CT | **不作为能力** |

各探针含 `SELF_CONTAINED.md`：核与 gen/compare 均 vendored。

---

## SIM 对照（2026-09-25 · Ascend910B4 · SIM_DIRECT=1 · seed=1 · batch=1）

| 实现 | Total tick | 正确性 | 能力 |
|------|------------|--------|------|
| aiv 抽离 | **≈14607** | PASS | `C-DSA-AIV-NTT` |
| cube 抽离 | **36138** | PASS | `C-DSA-CUBE-NTT` |
| 本仓改造（冻结） | 97584 | PASS | 否 |

---

## 修订

| 日期 | 变更 |
|------|------|
| 2026-09-25 | Drive aiv-ntt 入库；DSA 抽离；SIM 对照 |
| 2026-09-25 | 冻结本仓改造；`C-DSA-NTT` 仅第三方抽离 |
| 2026-09-25 | 抽离 cube（cann-ntt）；登记 `C-DSA-AIV-NTT` / `C-DSA-CUBE-NTT`；用例自包含 |
