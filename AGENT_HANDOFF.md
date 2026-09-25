# AGENT_HANDOFF

**日期**：2026-09-25  
**分支**：`cursor/freeze-agent-mldsa-ntt-author-only`（ML-DSA-87 KeyGen · route=aiv-ntt）

---

## ★ 现行实验

| 项 | 值 |
|----|-----|
| CT | `T-MLDSA-87-KEYGEN` · `permit=DENIED` · retrospective |
| 路线 | **仅 aiv-ntt** |
| `M_probe` | **∅**（Host 链齐） |
| `next_action` | **Stop**（不催升 Γ；设备 KeyGen/SIM 另开） |
| 已 `tests_ok` | PARAM-CARD · MOD-Q · AIV-NTT · NTT · SAMPLE · **PACK** · **KEYGEN(Host ACVP×25)** |

---

## ★ 下一刀（可选）

| 优先级 | 项 |
|--------|-----|
| P1 | 设备 AscendC KeyGen 编排（挂 `C-DSA-AIV-NTT`）+ SIM |
| P2 | 实验收工后批量 `确认 certified: …` |

---

## ★ 入口

| 项 | 路径 |
|----|------|
| CT | `docs/specs/closure-tables/T-MLDSA-87-KEYGEN.yaml` |
| KeyGen Host | `ascendc-tests/probe-f204-aiv-ntt-keygen-host/` |
| PACK | `ascendc-tests/probe-f204-aiv-ntt-pack-key/` |
