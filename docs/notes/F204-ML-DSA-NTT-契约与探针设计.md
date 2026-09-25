# F204 ML-DSA NTT/INTT（C-DSA-NTT）

**CT**：`T-MLDSA-87-KEYGEN` · retrospective  

---

## 资产

| 来源 | 路径 | 说明 |
|------|------|------|
| 原作者 aiv-ntt | `thirdparty/aiv-ntt/` | Drive 包；DSA+KEM |
| DSA 抽离探针 | `ascendc-tests/probe-f204-aiv-ntt-author/` | **唯一活跃能力证据**；Gather+lazy |
| 本仓改造（冻结） | `ascendc-tests/frozen/frozen-probe-f204-aiv-ntt/` | 原位 CT 标量；**不作为能力** |

---

## SIM 对照（2026-09-25 · Ascend910B4 · SIM_DIRECT=1 · seed=1）

| 实现 | Total tick | 正确性 | 能力 |
|------|------------|--------|------|
| 原作者抽离 | **14815** | PASS | **是**（`C-DSA-NTT`） |
| 本仓改造 | **97584**（≈6.6×） | PASS | **否**（已冻结） |

结论：应用侧挂靠 **author 抽离版**。真机 µs 见 `thirdparty/aiv-ntt/README.md`（ML-DSA 10.280 µs 基线）。

---

## 修订

| 日期 | 变更 |
|------|------|
| 2026-09-25 | Drive aiv-ntt 入库；DSA 抽离；SIM 对照 |
| 2026-09-25 | 用户判决：冻结本仓改造；`C-DSA-NTT` 仅 author |
