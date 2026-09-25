# AGENT_HANDOFF

**日期**：2026-09-25  
**分支**：`cursor/freeze-agent-mldsa-ntt-author-only`（ML-DSA-87 KeyGen · route=aiv-ntt）

---

## ★ 现行实验

| 项 | 值 |
|----|-----|
| CT | `T-MLDSA-87-KEYGEN` · `permit=DENIED` · retrospective |
| 路线 | **仅 aiv-ntt** |
| `M_probe` | **∅**（Host 链齐；设备标量 KeyGen 为可选 P1 已测） |
| `next_action` | **Stop**（不催升 Γ） |
| 已 `tests_ok` | PARAM-CARD · MOD-Q · AIV-NTT · NTT · SAMPLE · PACK · KEYGEN(Host ACVP×25) |
| 设备 SIM | `probe-f204-aiv-ntt-keygen-device` CPU+SIM PASS · Total tick **4798114**（标量 bring-up） |

---

## ★ 下一刀（可选）

| 优先级 | 项 |
|--------|-----|
| P2 | 设备路径换 Gather aiv-ntt / 向量化（压 tick；非本波） |
| P2 | 实验收工后批量 `确认 certified: …` |

---

## ★ 入口

| 项 | 路径 |
|----|------|
| CT | `docs/specs/closure-tables/T-MLDSA-87-KEYGEN.yaml` |
| KeyGen Host | `ascendc-tests/probe-f204-aiv-ntt-keygen-host/` |
| KeyGen Device | `ascendc-tests/probe-f204-aiv-ntt-keygen-device/`（UB 驻留 · SIM≈4850517） |
| PACK | `ascendc-tests/probe-f204-aiv-ntt-pack-key/` |
