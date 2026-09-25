# AGENT_HANDOFF

**日期**：2026-09-25  
**分支**：`cursor/freeze-agent-mldsa-ntt-author-only`（ML-DSA-87 KeyGen · route=aiv-ntt）

---

## ★ 现行实验

| 项 | 值 |
|----|-----|
| CT | `T-MLDSA-87-KEYGEN` · `permit=DENIED` · `gamma_policy=retrospective` |
| 路线 | **仅 aiv-ntt**（cube 旁路） |
| 已 `tests_ok` | PARAM-CARD · MOD-Q · AIV-NTT · NTT · **SAMPLE-KEYGEN**（Host ExpandS） |
| 下一刀 | **`Probe(C-DSA-PACK-KEY)`** |

证据：`ascendc-tests/probe-f204-aiv-ntt-sample-keygen/` · stage-gate `reviews/T-MLDSA-87-KEYGEN-Probe-SAMPLE-20260925.md` PASS。

---

## ★ 真机分流（摘要）

| 环境 | 主路径 |
|------|--------|
| GitCode CANNLab | `scripts/cannlab/`；禁 keepalive |
| HiDevLab | WebIDE 配方 |

详 [`AGENTS.md`](AGENTS.md)。

---

## ★ 入口

| 项 | 路径 |
|----|------|
| CT | `docs/specs/closure-tables/T-MLDSA-87-KEYGEN.yaml` |
| 参数卡 | `docs/specs/fips204-mldsa87-parameter-card.md` |
| SAMPLE 探针 | `ascendc-tests/probe-f204-aiv-ntt-sample-keygen/` |
| AIV-NTT | `ascendc-tests/probe-f204-aiv-ntt-author/` |
