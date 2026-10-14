# AGENT_HANDOFF

**日期**：2026-10-14  
**分支**：`cursor/slh-sha2-stable-wave2`（local ahead；用户要求暂不 push）  
**基线**：SLH-DSA **SHAKE+SHA2 × 六参数** × KeyGen/Sign/Verify stable AIV（36 算子）+ HashF Bridge 满核  

## ★ 机时纪律（钉死）

CONNECT_OK → sync → **整链不停** → STATUS → 本地 commit。例外才停。  
链：
- Sign：`scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh`
- KeyGen+Verify：`scripts/hidevlab/slhdsa_batch_kv_e2e_npu_chain.sh`

## ★ P0 — 端到端 `BATCH_INST` SHAKE-128f：**Sign + KeyGen + Verify 机时已齐**

### Sign（B3 + tile=4）

| 项 | 状态 |
|----|------|
| 代码 / CPU / NPU corr / lean 满核 | **PASS** |
| 满核吞吐 | `40×1` → **101.329** sig/s；`40×8` → **119.880** sig/s |
| 产物 | `/opt/cursor/artifacts/slhdsa_batch_e2e_chain_20261014T074734Z/` |

### KeyGen（跨槽 `XmssNodeCrossBatchK`）

| 项 | 状态 |
|----|------|
| 代码 / CPU / NPU corr / lean 满核 | **PASS** |
| 满核吞吐 | `40×1` → **2316.182** ops/s；`40×8` → **2867.755** ops/s |
| 产物 | `/opt/cursor/artifacts/slhdsa_batch_kv_e2e_20261014T081406Z/` |

### Verify（跨槽 `ForsPkFromSig` + `XmssPkFromSig`）

| 项 | 状态 |
|----|------|
| 代码 / CPU / NPU corr / lean 满核 | **PASS** |
| 满核吞吐 | `40×1` → **1643.891** ops/s；`40×8` → **2043.282** ops/s |
| 产物 | 同上 KV e2e stamp |

## 可选后续（有机时再开，仍整链）

- 扩参数 / SHA2 同结构 BATCH  
- 写入 `qa/pqc_operators_perf.md` 表 B（incubating 数字已在各 STATUS）  

## 口径

ΣTD µs；`ops/s=(N×K)/(ΣTD×1e-6)`；禁 host wall；禁全量 Sign SIM。
