# Stage-Gate Review — T-MLDSA-CUBE-KEYGEN-WAVE · Probe（C-DSA-CUBE-INTT）· 2026-10-02

**Reviewer**：Methodology Reviewer（独立 subagent · Probe-only · INTT fill）  
**CT**：`docs/specs/closure-tables/T-MLDSA-CUBE-KEYGEN-WAVE.yaml`  
**前置**：Expand **PASS**（r2）— `docs/specs/closure-tables/reviews/T-MLDSA-CUBE-KEYGEN-WAVE-Expand-2026-10-02-r2.md`  
**本评约束**：不改 `permit`（保持 `DENIED`）；不升 `gamma`；不 commit/push

## Verdict

**PASS**（2 minor）

## Findings

| severity | id | detail |
|----------|-----|--------|
| minor | G1 | `minimal_fill_head` 仍为 `C-DSA-CUBE-INTT`，但该 id 已 `tests_ok=true` 且不在 `missing`/`missing_probe`；队首语义应前移到首枚业务缺项 `C-DSA44-KEYGEN-CUBE`。不构成 blocker：`next_action=Probe`、`permit=DENIED` 与声称一致。 |
| minor | G6 | `PENDING_CERT.md` Expand 段仍写 `C-DSA-CUBE-INTT \| **false** \| E0b 核未接线`，与 `graph.yaml` `tests_ok=true` 及 CPU+SIM 证据矛盾。台账滞后；图谱侧已正确。 |

无 blocker / major。

## Evidence 对账

| 声称 | 结果 |
|------|------|
| `probe-f204-cube-intt-author` CPU+SIM PASS · tick **32225** | **OK** — `STATUS.md`；`cube_intt_cpu_b1.log` `[SUCCESS] … (cpu)` + 256 系数模 q 对拍；`cube_intt_sim_b1.log` `Total tick: 32225` + `[SUCCESS] … (sim)` |
| `graph.yaml` `C-DSA-CUBE-INTT` `tests_ok=true` | **OK** — `status=candidate` · `gamma=false` · evidence 指向探针与 artifact |
| CT `missing_probe=[]`；`missing` 仅三枚 KEYGEN-CUBE | **OK** — `missing ⊆ dep_star`；无幽灵 id |
| `next_action=Probe` · `permit=DENIED` | **OK** |
| 无 aiv-ntt `#include`/链接 | **OK** — 探针源仅本地 `op_kernel/*`；禁令仅见于注释/README 对照链；`CMakeLists` 不含 aiv/thirdparty 运行路径 |
| Expand r2 PASS 在案 | **OK** |

## G1–G8 摘要

| Gate | 结果 | 证据 |
|------|------|------|
| G1 CT 一致 | **PASS**（1 minor） | `route=cube-ntt`；`missing={44/65/87-KEYGEN-CUBE}`；`missing_probe=[]`；`permit=DENIED`；`next_action=Probe`；`gamma_policy=retrospective`。队首字段滞后见 findings。 |
| G2 未越界 | **PASS** | 无 `examples/` diff；`C-DSA-CUBE-INTT`/`KEYGEN-CUBE*` 均 `gamma=false`；本评不升 Γ、不授 `GRANTED` |
| G3 Dep*/Forbidden | **PASS** | 全部 id ∈ `graph.yaml`；`forbidden_hit=[]`；`X-NO-AIV-NTT-ON-CUBE-ROUTE` 仍约束；未脑补 id |
| G4 证据真实 | **PASS** | STATUS + `/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_intt_{cpu,sim}_b1.log` 存在且绿；用例根无 stray `*.dump`；`ascendc-tests/INDEX.md` 已挂 tick 32225 |
| G5 数学/RG 工具 | **PASS** | `rg_validate` on `docs/rg-mldsa-cube-keygen.yaml` → OK；SIM≠NPU；aiv tick 仅对照 |
| G6 tests_ok / M_probe | **PASS**（1 minor） | INTT `tests_ok=true` 与双模式绿匹配；三枚 KEYGEN-CUBE 仍 `tests_ok=false`；未假绿顶层业务。PENDING 行滞后见 findings。 |
| G7 命题边界 | **PASS** | 本刀仅 W1 原语 INTT；未开 Sign/Verify；未 Write `examples/`；未催升 Γ |
| G8 下一步建议 | **PASS** | 合法继续 **Probe**；前移 `minimal_fill_head`→`C-DSA44-KEYGEN-CUBE`；保持 `permit=DENIED` |

## recommended_next

`Probe` — 将 `minimal_fill_head` 前移为 **`C-DSA44-KEYGEN-CUBE`**（W2 业务首刀；仍限 `fill_whitelist`：`ascendc-tests/` / `library/shared/` 等）。

**保持** `permit=DENIED`（禁 `examples/` Write）。  
**保持** `gamma=false` / retrospective（本刀不催升 Γ）。  
建议主 Agent 同步刷新 `PENDING_CERT.md` 中 `C-DSA-CUBE-INTT` 为 `tests_ok=true`（及证据一句），并回写 CT.`stage_review` 指向本文件。

## 主 Agent 处置（本评授权范围）

- 落盘本文件；更新 `reviews/INDEX.md`
- **可** 更新 CT：`stage_review.stage=Probe` · `verdict=PASS` · `review_path`→本文件；`minimal_fill_head=C-DSA44-KEYGEN-CUBE`
- **不得** 改 `permit`（保持 `DENIED`）；**不得** 升 `gamma`；**不得** 开 `examples/**`
- **不得** commit/push（用户未授权）

## summary

W1 队首 `C-DSA-CUBE-INTT` 已有真实 CPU+SIM 绿（tick 32225）、图谱 `tests_ok=true`、CT `missing_probe=[]`，且无 aiv-ntt 依赖泄漏。  
Expand r2 前置闭合；越界与假绿未发生。  
两处台账滞后（队首字段、PENDING 行）为 minor，不挡本阶段 PASS。  
**Probe（INTT）PASS**；下一步仍 Probe，队首建议 `C-DSA44-KEYGEN-CUBE`，`permit` 仍 DENIED。
