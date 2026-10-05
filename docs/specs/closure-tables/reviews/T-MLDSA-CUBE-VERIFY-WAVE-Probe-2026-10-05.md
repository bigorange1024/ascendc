# Review · T-MLDSA-CUBE-VERIFY-WAVE · Probe Verify 波收束 · 2026-10-05

**CT**：`T-MLDSA-CUBE-VERIFY-WAVE`  
**焦点**：`C-DSA{44,65,87}-VERIFY-CUBE`  
**阶段**：Probe → **Stop**（Verify 波）  
**Reviewer**：Methodology Reviewer（独立 · Probe · Verify 44/65/87 收束）  
**前置**：KeyGen 波 Reviewer PASS（2026-10-03）；Sign 波探针绿（本评顺带纠偏 Sign CT 台账 Stop，**非** Sign 独立门禁 PASS）  
**本评约束**：不改 `permit`（保持 `DENIED`）；不升 `gamma`；不写 `examples/`

## 声称

| ID | CPU | SIM accept | SIM reject |
|----|-----|------------|------------|
| C-DSA44-VERIFY-CUBE | PASS | **2106910** | **2329598** |
| C-DSA65-VERIFY-CUBE | PASS | **2897088** | **2530317** |
| C-DSA87-VERIFY-CUBE | PASS | **3548417** | **3488891** |

- 禁 aiv-ntt；1-launch MIX；Host `A_expand`；44 γ₂=/88 · 65/87 γ₂=/32  
- CT：`missing=[]` · `missing_probe=[]` · `next_action=Stop` · `permit=DENIED`  
- `missing=[]` ≡ \(M_{\mathrm{probe}}=\emptyset\)；\(M_{\mathrm{cert}}\neq\emptyset\) ⇒ DENIED（retrospective）  
- NPU 真机对照待 ≥2026-10-08（国庆远程下电）

## 证据

| 项 | 路径 |
|----|------|
| 44/65/87 STATUS | `ascendc-tests/probe-f204-cube-verify-device-{44,65,87}/STATUS.md` |
| CPU/SIM logs | `/opt/cursor/artifacts/cube-verify-{44,65,87}-{cpu,sim}-{accept,reject}.log` |
| 设计 / 教训 / tick 对照 | `docs/notes/F204-ML-DSA-cube-Verify-*.md` · `…cube-vs-aiv-SIM-tick对照.md` |
| 战役 RG | `docs/rg-mldsa-cube-verify.yaml`（`rg_validate` OK） |
| 图谱 | `graph.yaml` · `PENDING_CERT.md` · candidate · gamma=false |
| qa | `qa/2026-10/2026-10-05-ML-DSA-cube-Verify波收口.md` · 月 INDEX 已登记 |

## Verdict

**PASS**（1 minor）

## Findings

| severity | id | detail |
|----------|-----|--------|
| minor | G7 | Sign CT 台账已对齐 Stop，但明示「未对本 Sign 波单独复评」。不挡本 Verify PASS；日后 Sign 独立门禁须另开复评。 |

r1 FAIL（3 major）已整改：删幽灵 `C-DSA87-ROUNDING`；SIGN CT/HANDOFF 三波 Stop 对齐；`qa/2026-10/INDEX.md` 补 10-05。

## Evidence 对账

| 声称 | 结果 |
|------|------|
| 44/65/87 CPU+SIM ACVP accept+reject | **OK** — 六份 cpu + 六份 sim log SUCCESS；tick 与 STATUS/PENDING 一致 |
| graph VERIFY-CUBE tests_ok · gamma=false | **OK** |
| rg_validate verify RG | **OK** |
| examples/ 未写；未升 Γ | **OK** |
| KEYGEN/SIGN/VERIFY CT 均为 Stop | **OK**（SIGN 为台账纠偏） |

## recommended_next

**Stop** — 保持 `permit=DENIED`；保持 gamma=false / retrospective。  
真机 NPU ≥2026-10-08 再采 `task_duration`；勿把本评当作升 Γ 或 Write 许可。
