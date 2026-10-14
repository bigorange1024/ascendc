# AGENT_HANDOFF

**日期**：2026-10-13  
**分支**：`cursor/slh-sha2-stable-wave2`（local ahead；用户要求暂不 push）  
**基线**：SLH-DSA **SHAKE+SHA2 × 六参数** × KeyGen/Sign/Verify stable AIV（36 算子）+ HashF Bridge 满核  
**机时**：NPU 未开则不用；开了再上机

## ★ P0 进行中 — 端到端 `BATCH_INST`

| 项 | 状态 |
|----|------|
| 语义 | 每核 K 份**完整** Sign；批 FORS_PRF 服务这 K 份 σ（非纯 HashF） |
| incubating SHAKE-128f Sign | `BATCH_INST` 已落；CPU N×K = 1×1/1×2/1×8/2×2 **PASS** |
| **SIM** | **排除门禁** |
| **NPU 正确性** | HiDevLab 910B3：**PASS** N×K = 1×1 / 1×8 / 2×2（2026-10-14） |
| **B1 FORS auth 跨批** | `ForsNodeCrossBatchK` 同层 PRF+F+HashH；CPU/NPU PASS；ΣTD stamp `…T042736Z`（K8 均摊未优于 K1，见 STATUS） |
| **NPU lean ΣTD** | B0 `…T041009Z` / B1 `…T042736Z`：见 incubating Sign STATUS |

## 口径锁定

- 表 A：端到端 `BATCH_INST=1` · `MULTI_INST∈{1,40}`  
- 表 B：端到端 `BATCH_INST=K`（主）· HashF batch=35 仅旁证  
- meta@32 WriteMetaSlot32；AIV_ONLY；禁 host wall  
- **禁**再开全量 Sign SIM 空转

## 上轮已完成（2026-10-11）

| 项 | 结果 |
|----|------|
| stable/incubating 36 树 | 已落 |
| CPU MI∈{1,2} × 36 | **72/72 PASS** |
| NPU MI=1 × 36 | **36/36 PASS** |
| E2E fullchip N∈{1,40} | **72/72 PASS** |
| HashF fullchip batch=1/35 × N∈{1,40} | **48/48 PASS** |
| 正式表 | `qa/pqc_operators_perf.md` §7–§9 |
