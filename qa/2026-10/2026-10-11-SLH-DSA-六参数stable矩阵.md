# 2026-10-11 — SLH-DSA SHAKE/SHA2 六参数 stable 矩阵

关键字：**stable** · **六参数** · SHAKE+SHA2 · 满核每核单用例 · HashF 满核每核 Batch · CPU 72/72 · NPU 36/36 · fullchip 72/72

## 范围

| 项 | 值 |
|----|-----|
| 树 | `examples/stable/slh-dsa/{shake,sha2}/…` × 6 参数 × 3 算子 = **36** |
| 主机 | HiDevLab Ascend910B4 · `ASCEND_DEVICE_ID=0` |
| 端到端语义 | **满核每核单用例**：`blockDim=N`；每 AIV 1 份完整 KG/Sign/Ver |
| HashF 语义 | **满核每核单用例** batch=1 / **满核每核 Batch** batch=35（Bridge OneShot） |
| 口径 | ΣTD µs；op/s=`N/(ΣTD×1e-6)`；η=`T1/TN`；**禁 host wall** |

## 正确性

| 阶 | 结果 |
|----|------|
| CPU `MULTI_INST∈{1,2}` × 36 | **72/72 PASS** |
| NPU `MULTI_INST=1` × 36 | **36/36 PASS**（`slh_all_npu_mi1_20261011T080326Z`） |
| NPU lean N∈{1,40} 端到端 | **72/72 PASS** |

## Fullchip stamp

| 族 | stamp | 格数 |
|----|-------|-----:|
| SHAKE E2E | `slhdsa_shake_aiv_fullchip_20261011T082616Z` | 36 |
| SHA2 E2E | `slhdsa_sha2_aiv_fullchip_20261011T091211Z` | 36 |
| HashF Bridge SHA2 | `slhdsa_sha2_hash_batch_fullchip_20261011T102041Z` | 24 |
| HashF Bridge SHAKE | `slhdsa_shake_hash_batch_fullchip_20261011T103544Z` | 24 |

原始 TSV：

- [`../../artifacts/2026-10-11-slhdsa-shake-aiv-fullchip-six/results.tsv`](../../artifacts/2026-10-11-slhdsa-shake-aiv-fullchip-six/results.tsv)
- [`../../artifacts/2026-10-11-slhdsa-sha2-aiv-fullchip-six/results.tsv`](../../artifacts/2026-10-11-slhdsa-sha2-aiv-fullchip-six/results.tsv)

正式表（端到端）：[`../pqc_operators_perf_910B3.md`](../pqc_operators_perf_910B3.md)  
- **表 A**（单核单用例 + 满核每核单用例）：§7 SHAKE · §8 SHA2  
- **表 B**（E2E `BATCH_INST` K=1 vs K=8）：§7/§8（2026-10-15 起；本日志当日尚未有）  

HashF Bridge 探针（`batch=1/35`，**非**端到端）已迁至当日日志：  
[`2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md`](2026-10-11-SLH-DSA-HashF-Bridge满核矩阵.md)

## 复现

```bash
HASH=shake bash scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh
HASH=sha2  bash scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh
HASH=sha2  bash scripts/hidevlab/slhdsa_hash_batch_fullchip_taskdur.sh
HASH=shake bash scripts/hidevlab/slhdsa_hash_batch_fullchip_taskdur.sh
```
