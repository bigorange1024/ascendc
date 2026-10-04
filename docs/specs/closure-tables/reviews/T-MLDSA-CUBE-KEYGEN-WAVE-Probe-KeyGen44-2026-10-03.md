# Review · T-MLDSA-CUBE-KEYGEN-WAVE · Probe KeyGen-44 · 2026-10-03

**CT**：`T-MLDSA-CUBE-KEYGEN-WAVE`  
**焦点**：`C-DSA44-KEYGEN-CUBE`  
**阶段**：Probe  
**Reviewer**：Methodology Reviewer（独立 · Probe-only · KeyGen-44）  
**前置**：Expand **PASS**（r2）· Probe-INTT **PASS**  
**本评约束**：不改 `permit`（保持 `DENIED`）；不升 `gamma`；不 commit/push

## 声称

- 探针 `ascendc-tests/probe-f204-cube-keygen-device-44/` · `kg_fused_1`（`MIX_AIC_1_2`，`blockDim=16`）
- CPU ACVP pk/sk **PASS**
- SIM ACVP pk/sk **PASS** · Total tick **1929816**
- 禁 aiv-ntt；INTT=换 inverse LUT；1 Host launch；`examples/` 未写
- `graph.yaml`：`C-DSA44-KEYGEN-CUBE.tests_ok=true`；CT `missing` 去掉 44；队首→`C-DSA65-KEYGEN-CUBE`
- **未** commit/push

## 证据

| 项 | 路径 |
|----|------|
| CPU | `/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_kg44_fuse_cpu.log` |
| SIM | `/opt/cursor/artifacts/dsa_cube_keygen_wave/cube_kg44_fuse_sim_dcci.log` |
| STATUS | `ascendc-tests/probe-f204-cube-keygen-device-44/STATUS.md` |
| 设计 | `docs/notes/F204-ML-DSA-cube-KeyGen-44-探针设计.md` |

## 关键修复（记入 KB）

标量 GM pad/copy ↔ Cube `DataCopy`：须 `DataCacheCleanAndInvalid`（整 DCache / CACHELINE_OUT）。缺则 CPU 绿、SIM t1@pk[32] 错。

## Verdict

**PASS**（2 minor）

## Findings

| severity | id | detail |
|----------|-----|--------|
| minor | G6 | `PENDING_CERT.md` 段首已写 KeyGen-44 `tests_ok=true`，但表内仍仅 `C-DSA-CUBE-NTT` / `C-DSA-CUBE-INTT` 两行，缺 `C-DSA44-KEYGEN-CUBE` 证据行。台账滞后；`graph.yaml` 侧已正确。 |
| minor | G4 | 探针树残留未编入 `CMakeLists` 的 `kg_aiv_stages.cpp`（`kg_sample` / `kg_matvec_reduce` / `kg_pack` · AIV_ONLY）。生产路径仅 `KERNEL_FILES=vendor/cube_ntt/ntt.cpp` + Host 单 launch `kg_fused_1`；不构成 aiv-ntt / 多 launch 泄漏。建议后续删或标废弃。 |

无 blocker / major。

## Evidence 对账

| 声称 | 结果 |
|------|------|
| CPU ACVP pk/sk PASS | **OK** — `cube_kg44_fuse_cpu.log`：`[OK] pk match 1312B` / `sk match 2560B` / `[SUCCESS] … (cpu)` |
| SIM ACVP + tick 1929816 | **OK** — `cube_kg44_fuse_sim_dcci.log`：`Total tick: 1929816` + pk/sk match + `[SUCCESS] … (sim)`；dbg `dcciMask=0xf` |
| `graph.yaml` `C-DSA44-KEYGEN-CUBE.tests_ok=true` | **OK** — evidence→设计 note / STATUS / 两份 artifact；`gamma=false` · `status=candidate` |
| CT `missing` 仅 65+87；`minimal_fill_head=C-DSA65-KEYGEN-CUBE` | **OK** — `missing_probe=[]`；`permit=DENIED`；`next_action=Probe`；`subsequence.KG-44=tests_ok` |
| 禁 aiv-ntt；DCCI；单 MIX | **OK** — `kg_fused_1` + `KERNEL_TYPE_MIX_AIC_1_2`；`FlushGmInt32Entire`/`DataCacheCleanAndInvalid`；INTT=`matrix_inv`；CMake 无 aiv-ntt；Host 仅一 launch |
| `examples/` 未写；permit DENIED | **OK** — git status 无 `examples/` diff |
| Expand/INTT 前置 | **OK** — Expand r2 PASS；Probe-INTT PASS 在案 |

## G1–G8（Reviewer 填）

| Gate | Verdict | Notes |
|------|---------|-------|
| G1 CT 一致 | **PASS** | `route=cube-ntt`；`missing={65,87}-KEYGEN-CUBE` ⊆ `dep_star`；44 已出 missing；`missing_probe=[]`；`minimal_fill_head=C-DSA65-KEYGEN-CUBE`；`permit=DENIED`；`next_action=Probe`；`gamma_policy=retrospective`；`stage_review.stage=Probe` |
| G2 未越界 | **PASS** | 无 `examples/` 写码；44/65/87-KEYGEN-CUBE 与 Cube NTT/INTT 均 `gamma=false`；本评不升 Γ、不授 `GRANTED` |
| G3 Dep*/Forbidden | **PASS** | 全部 id ∈ `graph.yaml`；`forbidden_hit=[]`；`X-NO-AIV-NTT-ON-CUBE-ROUTE` 仍在 44 deps；未脑补 id |
| G4 禁 aiv / 双主人 | **PASS**（1 minor） | 生产核仅 `kg_fused_1` MIX；业务 `leadAiv=AIV0@logical-block0`；无 aiv-ntt `#include`/链接；INTT=换 inverse LUT。残留未编译 `kg_aiv_stages.cpp` 见 findings |
| G5 证据可复核 | **PASS** | 两份 artifact 存在且绿；STATUS/设计/INDEX 一致挂 tick 1929816；用例根无 stray `*.dump` |
| G6 tests_ok / M_probe | **PASS**（1 minor） | 44 `tests_ok=true` 与 CPU+SIM ACVP 匹配；65/87 仍 `false`；未假绿队首外业务。PENDING 表缺 44 行见 findings |
| G7 permit/Write | **PASS** | `permit=DENIED` 未改；未 Write `examples/`；未催升 Γ；未 commit/push |
| G8 下一步 | **PASS** | 合法继续 **Probe**；队首 **`C-DSA65-KEYGEN-CUBE`**；保持 `permit=DENIED` |

**Overall**：**PASS**

## recommended_next

`Probe` — `minimal_fill_head=C-DSA65-KEYGEN-CUBE`（仍限 `fill_whitelist`：`ascendc-tests/` / `library/shared/` / CT·graph·notes）。

**保持** `permit=DENIED`（禁 `examples/` Write）。  
**保持** `gamma=false` / retrospective。  
建议主 Agent：在 `PENDING_CERT.md` 表增补 `C-DSA44-KEYGEN-CUBE | true | tick 1929816` 一行；可选清理未编入 CMake 的 `kg_aiv_stages.cpp`。

## 主 Agent 处置（本评授权范围）

- 落盘本文件；CT.`stage_review.reviewer` → **PASS**
- **不得** 改 `permit`（保持 `DENIED`）；**不得** 升 `gamma`；**不得** 开 `examples/**`
- **不得** commit/push（用户未授权）

## summary

W2 队首 `C-DSA44-KEYGEN-CUBE` 已有真实 CPU+SIM ACVP 绿（tick **1929816**）、图谱 `tests_ok=true`、CT `missing` 仅剩 65+87，且生产路径为单 MIX `kg_fused_1` + DCCI、无 aiv-ntt。  
两处台账/卫生 minor（PENDING 缺行、残留未编译 AIV_ONLY 入口）不挡本阶段 PASS。  
**Probe（KeyGen-44）PASS**；下一步仍 Probe，队首 `C-DSA65-KEYGEN-CUBE`，`permit` 仍 DENIED。
