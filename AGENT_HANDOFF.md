# AGENT_HANDOFF

**日期**：2026-10-14  
**分支**：`cursor/slh-sha2-stable-wave2`（local ahead；用户要求暂不 push）  
**基线**：SLH-DSA **SHAKE+SHA2 × 六参数** × KeyGen/Sign/Verify stable AIV（36 算子）+ HashF Bridge 满核  

## ★ 机时纪律（钉死）

CONNECT_OK → sync → **整链不停** → STATUS → 本地 commit。例外才停。  
链：`scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`

## ★ P0 — 端到端 `BATCH_INST` SHAKE-128f Sign：**B3 机时已齐**

| 项 | 状态 |
|----|------|
| B3 + tile=4 代码 | 已落 |
| CPU | PASS（含 K=4） |
| NPU 正确性 | **PASS** `1×1/1×4/1×8/2×2`（`…T074734Z`） |
| NPU lean | **PASS** 单核+双核+**满核 40×1 / 40×8** |
| 满核吞吐 | `40×1` → **101.329** sig/s；`40×8` → **119.880** sig/s |
| SIM | 排除 |

产物：`/opt/cursor/artifacts/slhdsa_batch_e2e_chain_20261014T074734Z/`

## 可选后续（有机时再开，仍整链）

- 扩参数 / SHA2 同结构 BATCH  
- 写入 `qa/pqc_operators_perf.md` 表 B（incubating 数字已在 STATUS）  

## 口径

ΣTD µs；`sig/s=(N×K)/(ΣTD×1e-6)`；禁 host wall；禁全量 Sign SIM。
