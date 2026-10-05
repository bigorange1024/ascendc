# Review · T-MLDSA-CUBE-SIGN-WAVE · Probe Sign 波收束 · 2026-10-05

**CT**：`T-MLDSA-CUBE-SIGN-WAVE`  
**焦点**：`C-DSA{44,65,87}-SIGN-CUBE`  
**阶段**：Probe → **Stop**（Sign 波 · **独立补档**）  
**Reviewer**：Methodology Reviewer（独立 · 回应 Verify 评审 minor G7）  
**前置**：KeyGen 波 Reviewer PASS（2026-10-03）；Verify 波 PASS 不替代本评  
**本评约束**：不改 `permit`（保持 `DENIED`）；不升 `gamma`；不写 `examples/`

## 声称

| ID | CPU | SIM tick | 备注 |
|----|-----|----------|------|
| C-DSA44-SIGN-CUBE | PASS | **7468511** | γ₂=/88 · tg8 tc106 |
| C-DSA65-SIGN-CUBE | PASS | **4187034** | sk 三堵墙 · tg10 tc136 |
| C-DSA87-SIGN-CUBE | PASS | **5013436** | γ₂=/32 · tg12 tc166 |

- 禁 aiv-ntt；1-launch MIX；拒采环满 6 墙；跳墙实验 **REJECT**
- CT：`missing=[]` · `missing_probe=[]` · `next_action=Stop` · `permit=DENIED`
- NPU 真机对照待 ≥2026-10-08

## 证据

| 项 | 路径 |
|----|------|
| STATUS | `ascendc-tests/probe-f204-cube-sign-device-{44,65,87}/STATUS.md` |
| CPU ACVP | `/opt/cursor/artifacts/sign{44,65,87}_cpu_acvp_pass.log` |
| SIM ACVP | `/opt/cursor/artifacts/sign{44,65,87}_sim_full_acvp_pass.log` |
| 拒采跳墙 | `qa/2026-10/2026-10-04-cube-Sign-拒采跳墙负结果.md` |
| 设计 | `docs/notes/F204-ML-DSA-cube-Sign-波与44探针设计.md` |
| 战役 RG | `docs/rg-mldsa-cube-sign.yaml`（本轮迁对象节点；`rg_validate` 应对齐 Verify） |

## Verdict

**PASS**（r2：r1 两处 minor 已关闭 — RG `rg_validate` OK · CT evidence 已挂六份 artifact）

## Findings（r1 · 已关闭）

| severity | id | detail | r2 |
|----------|-----|--------|----|
| minor | G5 | 旧字符串 nodes → validate 崩 | **closed** · 已迁 reasoning-graph |
| minor | G4 | CT evidence 未挂 artifact | **closed** · 已挂六 log |

## Evidence 对账

| 声称 | 结果 |
|------|------|
| 44/65/87 CPU+SIM ACVP | **OK** — 六 log SUCCESS；tick 与 STATUS/PENDING 一致 |
| graph SIGN-CUBE tests_ok · gamma=false | **OK** |
| 拒采跳墙 REJECT 已归档 · 生产全墙 | **OK** |
| examples/ 未写；未升 Γ | **OK** |

## recommended_next

**Stop** — 保持 `permit=DENIED`；保持 gamma=false / retrospective。  
真机 NPU ≥2026-10-08；勿把本评当作升 Γ 或 Write 许可。
