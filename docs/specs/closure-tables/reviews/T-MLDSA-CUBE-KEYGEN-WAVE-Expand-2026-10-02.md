# Stage-Gate Review — T-MLDSA-CUBE-KEYGEN-WAVE · Expand · 2026-10-02

**Reviewer**：Methodology Reviewer（独立 subagent · Expand-only）  
**CT**：`docs/specs/closure-tables/T-MLDSA-CUBE-KEYGEN-WAVE.yaml`  
**主 Agent 整改轮次**：0（首评）  
**permit 处置**：本评 **不** 改 CT.`permit`（保持 `DENIED`）

## Verdict

**FAIL**

## Findings

| severity | id | detail |
|----------|-----|--------|
| blocker | G3 | `missing` 含 `C-DSA44/65/87-KEYGEN-CUBE`，但 `graph.yaml` **无**对应 candidate 节点。Skill：缺项只可来自已登记 id；CT 自身 `warn` 亦要求先入库再宣称 Missing 封闭。 |
| blocker | G3 | `dep_star` 含未入库 id：`C-DSA87-SAMPLE-KEYGEN`、`C-DSA87-PACK-KEY`、`X-NO-AIV-NTT-ON-CUBE-ROUTE`。图谱实际 id 为 `C-DSA-SAMPLE-KEYGEN` / `C-DSA-PACK-KEY`；`X-NO-AIV-NTT-ON-CUBE-ROUTE` 不存在（近邻仅有 `X-NO-NTT-MATMUL`）。 |
| major | G1 | `missing \ dep_star = {C-DSA44-KEYGEN-CUBE, C-DSA65-KEYGEN-CUBE, C-DSA87-KEYGEN-CUBE}`，违反 CT schema「`missing = dep_star \ Γ`」。 |
| major | G5 | `fill_whitelist` / 战役期望路径 `docs/rg-mldsa-cube-keygen.yaml` **不存在**，无法 `rg_validate`；Expand 未落战役 RG。 |
| minor | G4 | `F204-ML-DSA-cube-KeyGen-实现过程分析.md` 文首仍标「草稿填表中 / 待 E1 填全」，但 §E2 与结论已可支撑「队首=Cube-INTT」；收束前应收口状态句。 |

非 blocker（本阶段通过项，见下表）：G2 未改 `examples/`、未升 `gamma`；G6 `C-DSA-CUBE-INTT.tests_ok=false` 与 E0b 一致；G7 未偷塞 Sign/Verify Write / 升 Γ；G8 队首意图正确但 **Expand 未闭合前不得开 Probe**。

## G1–G8 摘要

| Gate | 结果 | 证据 |
|------|------|------|
| G1 CT 一致 | **FAIL** | `goal/route=cube-ntt`、`permit=DENIED`、`missing_probe=[C-DSA-CUBE-INTT]`、`next_action=Expand` 与 W0 叙事一致；但 `missing ⊈ dep_star`，且 `dep_star` 含幽灵 id。 |
| G2 未越界 | **PASS** | 工作树无 `examples/` / `ascendc-tests/` 写码 diff；`graph.yaml` 仅增 `C-DSA-CUBE-INTT` candidate（`gamma=false`）。 |
| G3 Dep*/Forbidden | **FAIL** | 三枚 `*-KEYGEN-CUBE` 未入库却进 `missing`；三枚 `dep_star` id 不在 `graph.yaml`；`forbidden_hit=[]` 可接受，但禁 aiv 约束节点未以合法 X-/Forbidden id 登记。 |
| G4 证据真实 | **PASS**（1 minor） | E0：`/opt/cursor/artifacts/dsa_cube_keygen_wave/E0_SUMMARY.md` + `e0b_intt.log`（`NO_INTT_IN_KERNEL`、tiling 28B）；战役 / 实现分析 / INTT 设计笔记与 `docs/notes/INDEX.md` 已挂；分析文首状态句过时 = minor。 |
| G5 数学/RG 工具 | **FAIL** | 无 `docs/rg-mldsa-cube-keygen.yaml`；未跑通战役 `rg_validate`。未把 SIM 当 NPU；E0c 明确 aiv Gather-INTT 仅对照。 |
| G6 tests_ok / M_probe | **PASS** | `C-DSA-CUBE-INTT`：`tests_ok=false`；`missing_probe` 仅队首；未把 KeyGen 顶层假绿。 |
| G7 命题边界 | **PASS** | W0 仅 Expand 文档+CT+candidate；禁双主人 / 禁 aiv 生产路径已钉；未开 Sign CT、未 Write `examples/`。 |
| G8 下一步建议 | **FAIL→Stop 整改** | 意图 `Probe` + `minimal_fill_head=C-DSA-CUBE-INTT` 在图谱闭合后合法；**本轮因 G1/G3/G5 禁止推进**。 |

## required_fixes

1. **入库 candidate**（`graph.yaml`）：`C-DSA44-KEYGEN-CUBE`、`C-DSA65-KEYGEN-CUBE`、`C-DSA87-KEYGEN-CUBE`（`tests_ok=false`；deps 含 `C-DSA-CUBE-NTT`/`C-DSA-CUBE-INTT` 与对应参数卡等）。  
2. **修正 `dep_star`**：将 `C-DSA87-SAMPLE-KEYGEN` → `C-DSA-SAMPLE-KEYGEN`；`C-DSA87-PACK-KEY` → `C-DSA-PACK-KEY`；登记或改写 `X-NO-AIV-NTT-ON-CUBE-ROUTE`（新 Forbidden/X 节点，或并入已存在禁令 id 并改 CT 引用）。  
3. **闭合 Missing 几何**：把三枚 `*-KEYGEN-CUBE` **写入 `dep_star`**（或从 `missing` 移除直到入库）；保证 `missing ⊆ dep_star` 且全部 ∈ `graph.yaml`。  
4. **落盘战役 RG**：新建 `docs/rg-mldsa-cube-keygen.yaml`，跑  
   `python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml docs/rg-mldsa-cube-keygen.yaml`  
   （可选 `scripts/rg_viz.py`）；回写 CT evidence。  
5. **收口分析笔记状态句**（「草稿/待 E1」→ Expand 定稿或标明已够 W0）。  
6. **复跑本 Expand Reviewer**；**PASS 前**保持 `next_action=Expand`、`permit=DENIED`；**禁止**开 W1 Probe 写码。

## recommended_next

`Stop`（Expand 整改）— **不要** 进入 `Probe` / 不要改 `minimal_fill_head` 开工。

整改并复验 **PASS** 后预期：`next_action=Probe`，`minimal_fill_head=C-DSA-CUBE-INTT`（仍 `permit=DENIED` 对 `examples/`）。

## summary

W0 文档与 E0b「核无 INTT」证据方向正确，队首意图是 `C-DSA-CUBE-INTT`，且未越界写 `examples/`。  
但 Dep*/Missing 含未入库 id、`missing ⊈ dep_star`、战役 RG 缺失 → Expand **未闭合**。  
**FAIL**；先按 required_fixes 改 CT/图谱/RG，再评一次 Expand。
