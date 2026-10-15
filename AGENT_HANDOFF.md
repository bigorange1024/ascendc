# AGENT_HANDOFF

**日期**：2026-10-15  
**分支**：`cursor/slh-sha2-stable-wave2`（local ahead；用户要求暂不 push）  
**基线**：SLH-DSA **SHAKE+SHA2 × 六参数** × KeyGen/Sign/Verify stable AIV（36 算子）+ HashF Bridge 满核  

## ★ 机时纪律（钉死）

CONNECT_OK → sync → **整链不停** → STATUS → 本地 commit。例外才停。  
链：
- 全参数 BATCH：`scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh`
- Sign only：`scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`
- KeyGen+Verify 128f：`scripts/hidevlab/slhdsa_batch_kv_e2e_npu_chain.sh`

## ★ P0 — `BATCH_INST` 全参数组（shake+sha2 × 6 × KG/Sign/Ver）

**范围钉死**：HASH∈{shake,sha2} × PARAM∈{128s,128f,192s,192f,256s,256f} × MODE∈{keygen,sign,verify} = **36 算子**；每算子 corr{1×1,1×8}+lean（KG/Ver 另 40×1）。

| 项 | 状态 |
|----|------|
| 代码铺开 | incubating **36** 树均已挂 `BATCH_INST`（shake 跨槽批 / sha2 阶段 0 串行槽） |
| CPU 矩阵 | **72/72 PASS**（36×{1×1,1×8}）`slhdsa_batch_allparams_cpu_20261014T085544Z` |
| NPU 整链（首跑） | **108/108 PASS** `slhdsa_batch_allparams_20261014T090125Z`（含 retry 128s-keygen-lean） |
| NPU 加固复测 | **108/108 PASS · 0 FAIL** `slhdsa_batch_allparams_retest_20261015T005622Z`（lean 真参数标签 + run.sh mkdir；无硬编码 `slh_128f_*` 串台） |
| 失败补跑 | `scripts/hidevlab/slhdsa_batch_allparams_retry_failed.sh` |

### 口径

- SHAKE-128*（n=16）：跨槽 Hash 批（Sign/KeyGen/Verify 专用路径）
- SHAKE-192/256 与 SHA2：每核 K 份完整用例；核内串行槽（n≠16 / SHA2 阶段 0）
- ΣTD µs；`ops/s=(N×K)/(ΣTD×1e-6)`；禁 host wall

### 脚本 / 产物

- NPU：`scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh`
- 产物：`/opt/cursor/artifacts/slhdsa_batch_allparams_retest_20261015T005622Z/`、`…_retest_COVERAGE.md`
