# Stage-Gate Review — T-MLDSA-CUBE-KEYGEN-WAVE · Expand · 2026-10-02 · r2

**Reviewer**：Methodology Reviewer（独立 subagent · Expand-only · 复验）  
**CT**：`docs/specs/closure-tables/T-MLDSA-CUBE-KEYGEN-WAVE.yaml`  
**主 Agent 整改轮次**：1（首评 FAIL → 本轮复验）  
**对照 FAIL**：`docs/specs/closure-tables/reviews/T-MLDSA-CUBE-KEYGEN-WAVE-Expand-2026-10-02.md`  
**permit 处置**：本评 **不** 改 CT.`permit`（保持 `DENIED`）；**不** 代主 Agent 改 `next_action`

## Verdict

**PASS**

## Findings

| severity | id | detail |
|----------|-----|--------|
| — | — | 无 blocker / major / minor。首评 G1/G3/G5 与 G4 minor 均已按 required_fixes 闭合。 |

## required_fixes 对账

| # | 要求 | 结果 |
|---|------|------|
| 1 | 入库 `C-DSA44/65/87-KEYGEN-CUBE`（`tests_ok=false`） | **OK** — `graph.yaml` 三节点 `status=candidate`、`gamma=false`、`tests_ok=false`；deps 含 Cube NTT/INTT + `X-NO-AIV-NTT-ON-CUBE-ROUTE` |
| 2 | `dep_star` 幽灵 id → 合法 id；登记 `X-NO-AIV-NTT-ON-CUBE-ROUTE` | **OK** — 无 `C-DSA87-SAMPLE/PACK-KEYGEN`；87 用 `C-DSA-SAMPLE-KEYGEN` / `C-DSA-PACK-KEY`；X 节点 `kind=forbidden` 已登记 |
| 3 | `missing ⊆ dep_star`；全部 ∈ graph | **OK** — `missing - dep_star = ∅`；`dep_star`/`missing` 相对 graph 无幽灵 id |
| 4 | 战役 RG + `rg_validate` | **OK** — `docs/rg-mldsa-cube-keygen.yaml` 存在；`rg_validate` exit 0（「推理图谱结构一致性 OK」）；`.viz.html` 已落盘 |
| 5 | 分析笔记状态句收口 | **OK** — `F204-ML-DSA-cube-KeyGen-实现过程分析.md` 文首：**Expand 定稿**（非草稿） |
| 6 | PASS 前 `next_action=Expand`、`permit=DENIED` | **OK** — CT 仍为 `Expand` / `DENIED`；本评不改 permit |

## G1–G8 摘要

| Gate | 结果 | 证据 |
|------|------|------|
| G1 CT 一致 | **PASS** | `goal/route=cube-ntt`；`permit=DENIED`；`missing={CUBE-INTT,44/65/87-KEYGEN-CUBE}` ⊆ `dep_star`；`missing_probe=[C-DSA-CUBE-INTT]`；`gamma_policy=retrospective`；`next_action=Expand`（复验前正确驻留） |
| G2 未越界 | **PASS** | 工作树无 `examples/` / `ascendc-tests/` 写码 diff；新节点均 `gamma=false` / 未升 certified |
| G3 Dep*/Forbidden | **PASS** | 全部 id ∈ `graph.yaml`；三枚 KEYGEN-CUBE + CUBE-INTT + X-NO-AIV 已入库；`forbidden_hit=[]`；禁 aiv 以 Forbidden 节点约束 |
| G4 证据真实 | **PASS** | E0：`/opt/cursor/artifacts/dsa_cube_keygen_wave/E0_SUMMARY.md` + `e0b_intt.log` 存在；战役 / 实现分析（定稿）/ INTT 设计 / `docs/notes/INDEX.md` 挂接；RG 路径在 CT `campaign_rg` |
| G5 数学/RG 工具 | **PASS** | `python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml docs/rg-mldsa-cube-keygen.yaml` → OK；未把 SIM 当 NPU；aiv 仅对照 |
| G6 tests_ok / M_probe | **PASS** | 四枚 missing 均 `tests_ok=false`；`missing_probe` 仅队首 `C-DSA-CUBE-INTT`；未假绿顶层 KeyGen-CUBE |
| G7 命题边界 | **PASS** | W0 仅 Expand 文档+CT+candidate+RG；未开 Sign/Verify CT；未 Write `examples/`；未催升 Γ |
| G8 下一步建议 | **PASS** | Expand 已闭合 → 合法推进 **Probe**；队首 `minimal_fill_head=C-DSA-CUBE-INTT`；仍 `permit=DENIED` |

## recommended_next

`Probe` — `minimal_fill_head=C-DSA-CUBE-INTT`  
（仅 `ascendc-tests/` / `library/shared/` 等 whitelist；**禁止** `examples/` Write；**保持** `permit=DENIED`）

## 主 Agent 处置（本评授权范围）

- 落盘本文件；更新 `reviews/INDEX.md`（r2）  
- **可** 将 CT.`next_action` → `Probe`；`stage_review.reviewer` → `PASS`；`stage_review.review_path` → 本文件  
- **不得** 改 `permit`（保持 `DENIED`）；**不得** 升 `gamma`；**不得** 开 `examples/**/cube-ntt`  
- **不得** commit/push（用户未授权）

## summary

首评 FAIL 的 Dep*/Missing 幽灵 id、`missing ⊈ dep_star`、缺战役 RG、分析笔记草稿状态句均已整改。  
机读几何与 `rg_validate` 通过；队首仍为 `C-DSA-CUBE-INTT`；越界与假绿未再发生。  
**Expand PASS**；下一刀 Probe（head=`C-DSA-CUBE-INTT`），`permit` 仍 DENIED。
