# Review · T-MLDSA-CUBE-KEYGEN-WAVE · Probe KeyGen 65/87 收束 · 2026-10-03

**CT**：`T-MLDSA-CUBE-KEYGEN-WAVE`  
**焦点**：`C-DSA65-KEYGEN-CUBE` + `C-DSA87-KEYGEN-CUBE`（44 已齐）  
**阶段**：Probe → **Stop**（KeyGen 波）  
**Reviewer**：Methodology Reviewer（独立 · Probe · KeyGen 65/87 收束）  
**前置**：Expand **PASS**（r2）· Probe-INTT **PASS** · Probe-KeyGen44 **PASS**  
**本评约束**：不改 `permit`（保持 `DENIED`）；不升 `gamma`；不 commit/push；不写 `examples/`

## 声称

| ID | CPU | SIM tick |
|----|-----|----------|
| C-DSA44-KEYGEN-CUBE | PASS | 1929816（初绿）· recheck **1897300**（全 AIV flush 后仍绿） |
| C-DSA65-KEYGEN-CUBE | PASS | **3045077** |
| C-DSA87-KEYGEN-CUBE | PASS | **4796382** |

- 禁 aiv-ntt；INTT=换 LUT；1-launch MIX；`examples/` 未写；未 commit/push
- 65：η=4 独立 `RejEta`/`PolyUniformEta`/`PolyEtaPack`（对照 aiv-65，未链接）
- 87：(8,7) 参数卡；η=2 路径同 44
- SIM 相位墙：leadAiv pad flush + **全 AIV** `FlushAivEntireDataCache`
- CT：`missing=[]` · `next_action=Stop` · `permit=DENIED`

## 证据

| 项 | 路径 |
|----|------|
| 65 CPU/SIM | `/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_kg65_fuse_{cpu,sim}.log` |
| 87 CPU/SIM | `/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_kg87_fuse_{cpu,sim}.log` |
| 44 recheck | `/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_kg44_fuse_sim_recheck.log` |
| 摘要 | `/opt/cursor/artifacts/dsa_cube_keygen_wave/W2_KEYGEN_ALL_SUMMARY.md` |
| STATUS | `ascendc-tests/probe-f204-cube-keygen-device-{44,65,87}/STATUS.md` |
| 设计 | `docs/notes/F204-ML-DSA-cube-KeyGen-65-87-参数影响.md` |

## Verdict

**PASS**（1 minor）

## Findings

| severity | id | detail |
|----------|-----|--------|
| minor | G5 | `docs/rg-mldsa-cube-keygen.yaml` 仍写 KEYGEN-CUBE `tests_ok=false`，且有 `status: active` 节点；与 `graph.yaml`/`CT` 已齐事实滞后。不挡本阶段；建议主 Agent 回写 RG 为 verified / 对齐 tests_ok。 |

无 blocker / major。  
（声称草稿把 44 recheck 仍标 1929816：实际 recheck log tick=**1897300** 且 pk/sk PASS；本评已按 artifact 纠正，不另记 major。）

## Evidence 对账

| 声称 | 结果 |
|------|------|
| 65 CPU+SIM ACVP · tick 3045077 | **OK** — cpu：`pk 1952`/`sk 4032`；sim：`Total tick: 3045077` + pk/sk + `[SUCCESS] … (sim)` |
| 87 CPU+SIM ACVP · tick 4796382 | **OK** — cpu：`pk 2592`/`sk 4896`；sim：`Total tick: 4796382` + pk/sk + `[SUCCESS] … (sim)` |
| 44 recheck PASS | **OK** — `cube_kg44_fuse_sim_recheck.log`：tick **1897300** · pk 1312 / sk 2560 · SUCCESS（相对初绿 1929816 为全 AIV flush 后重测） |
| `graph.yaml` 65/87 `tests_ok=true` | **OK** — evidence→参数影响 note / STATUS / fuse cpu+sim artifacts；`gamma=false` · `status=candidate` |
| CT `missing=[]` · `next_action=Stop` · `permit=DENIED` | **OK** — `minimal_fill_head=null`；`forbidden_hit=[]`；`subsequence` KG-44/65/87 均为 `tests_ok` |
| 65 η=4 helpers；无 aiv-ntt 链接 | **OK** — `params.hpp` `kEta=4`；(6,5)；`dsa_gm_helpers.hpp` 有 η=4 `RejEta`/`PolyUniformEta`/`PolyEtaPack`；CMake `KERNEL_FILES=vendor/cube_ntt/ntt.cpp` only |
| 87 (8,7)·η=2；Flush 相位墙 | **OK** — `kK=8`/`kL=7`/`kEta=2`；三探针 `ntt.cpp` 均有 `FlushAivEntireDataCache`；`kg_fused_1` + `KERNEL_TYPE_MIX_AIC_1_2`；业务 `leadAiv=AIV0@logical-block0` |
| `examples/` 未写；未 commit/push | **OK** — `git status` 无 `examples/` 条目；工作树未要求本评提交 |

## G1–G8（Reviewer 填）

| Gate | Verdict | Notes |
|------|---------|-------|
| G1 CT 一致 | **PASS** | `route=cube-ntt`；`missing=[]` ⊆ `dep_star`；`missing_probe=[]`；`permit=DENIED`；`next_action=Stop`；`minimal_fill_head=null`；`gamma_policy=retrospective`；`stage_review.stage=Probe` |
| G2 未越界 | **PASS** | 无 `examples/` 写码；44/65/87-KEYGEN-CUBE 与 Cube NTT/INTT 均 `gamma=false`；本评不升 Γ、不授 `GRANTED` |
| G3 Dep*/Forbidden | **PASS** | 全部 id ∈ `graph.yaml`；`forbidden_hit=[]`；`X-NO-AIV-NTT-ON-CUBE-ROUTE` 在 44/65/87 deps；87 采样/pack 挂靠既有 `C-DSA-SAMPLE-KEYGEN`/`C-DSA-PACK-KEY`（CT warn 已披露） |
| G4 禁 aiv / 双主人 | **PASS** | 生产核仅 `kg_fused_1` MIX；单 leadAiv；无 aiv-ntt `#include`/链接；INTT=换 inverse LUT；CMake 仅 vendored `cube_ntt/ntt.cpp` |
| G5 证据可复核 | **PASS**（1 minor） | 65/87/44-recheck artifacts 存在且绿；STATUS/INDEX/PENDING_CERT 与 tick 一致。RG yaml 台账滞后见 findings |
| G6 tests_ok | **PASS** | 44/65/87 `tests_ok=true` 与 CPU+SIM ACVP 匹配；`missing=[]`；未假绿 NPU/未点名算子 |
| G7 permit | **PASS** | `permit=DENIED` 未改；未 Write `examples/`；未催升 Γ；未 commit/push |
| G8 下一步 | **PASS** | 合法 **Stop**（KeyGen 波齐）；Sign/Verify 须另开 CT；保持 `permit=DENIED` |

**Overall**：**PASS**

## recommended_next

`Stop` — KeyGen 波（44→65→87）探针证据齐；本 CT 不再推进 `minimal_fill_head`。

**保持** `permit=DENIED`（禁 `examples/` Write）。  
**保持** `gamma=false` / retrospective。  
下一战役波（Sign）须**新 CT**，不得在本 CT 内偷开。  
建议主 Agent：回写 `docs/rg-mldsa-cube-keygen.yaml` 中 KEYGEN-CUBE `tests_ok` / active→verified；战役 note 状态行改为 KeyGen Stop。

## 主 Agent 处置（本评授权范围）

- 落盘本文件；CT.`stage_review.reviewer` → **PASS**
- 增补 `reviews/INDEX.md` 一行
- 可选：战役 note 状态行 → KeyGen Stop
- **不得** 改 `permit`（保持 `DENIED`）；**不得** 升 `gamma`；**不得** 开 `examples/**`
- **不得** commit/push（用户未授权）

## summary

KeyGen cube 波三参数组均有真实 CPU+SIM ACVP 绿（65 tick **3045077**、87 tick **4796382**；44 全 AIV flush recheck tick **1897300** 仍绿），`graph.yaml` `tests_ok=true`，CT `missing=[]` / `next_action=Stop` / `permit=DENIED`，生产路径为单 MIX `kg_fused_1` + 全 AIV DCCI、无 aiv-ntt；65 具备独立 η=4 helpers。  
1 处 RG 台账 minor 不挡 PASS。  
**Probe（KeyGen 65/87 收束）PASS** → **KeyGen Stop**；`permit` 仍 DENIED。
