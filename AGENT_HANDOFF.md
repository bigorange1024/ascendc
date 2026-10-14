# AGENT_HANDOFF

**日期**：2026-10-14  
**分支**：`cursor/slh-sha2-stable-wave2`（local ahead；用户要求暂不 push）  
**基线**：SLH-DSA **SHAKE+SHA2 × 六参数** × KeyGen/Sign/Verify stable AIV（36 算子）+ HashF Bridge 满核  

## ★ 机时纪律（钉死）

CONNECT_OK → sync → **整链不停** → STATUS → 本地 commit。例外才停。  
链：
- 全参数 BATCH：`scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh`
- Sign only：`scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`
- KeyGen+Verify 128f：`scripts/hidevlab/slhdsa_batch_kv_e2e_npu_chain.sh`

## ★ P0 — `BATCH_INST` 全参数组（shake+sha2 × 6 × KG/Sign/Ver）

| 项 | 状态 |
|----|------|
| 此前仅测 | **SHAKE-128f**（已纠正） |
| 代码铺开 | incubating **36** 树均已挂 `BATCH_INST`（shake 跨槽批 / sha2 阶段 0 串行槽） |
| CPU 矩阵 | **72/72 PASS**（×{1×1,1×8}）`slhdsa_batch_allparams_cpu_20261014T085544Z` |
| NPU 整链 | **进行中** `slhdsa_batch_allparams_20261014T090125Z`（corr+lean；勿并行第二链） |

### 口径

- SHAKE-128*（n=16）：跨槽 Hash 批（Sign/KeyGen/Verify 专用路径）
- SHAKE-192/256 与 SHA2：每核 K 份完整用例；核内串行槽（n≠16 / SHA2 阶段 0）
- ΣTD µs；`ops/s=(N×K)/(ΣTD×1e-6)`；禁 host wall

### 脚本

- 移植：`scripts/slhdsa_batch_inst_port_all_params.sh`
- CPU：`scripts/slhdsa_batch_allparams_cpu_matrix.sh`
- NPU：`scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh`
