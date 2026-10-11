# STATUS — probe-f205-slhdsa-sha2-hash-batch

| 项 | 值 |
|----|-----|
| **目的** | SHA2 Bridge HashF：单用例 + Batch（对齐 SHAKE `bridge_oneshot`） |
| **实现** | 1 AIV · N× `Fips205Sha2::HashF` |
| **Golden** | **liboqs** `prm->h_f`（辅证 hashlib 同式）；`host_liboqs_hashf.c` |
| **NPU** | lean ΣTD：`scripts/hidevlab/sha2_hash_batch_npu_lean_taskdur.sh`；正确性 vs liboqs 见下 |

## 矩阵（2026-10-11）

| 环境 | batch=1 | batch=35 | vs |
|------|:-------:|:--------:|----|
| CPU 六参数 | **PASS** | **PASS** | liboqs + hashlib |
| SIM 六参数 | **PASS** | **PASS** | liboqs（嵌入） |
| NPU 六参数 | **PASS** | **PASS** | liboqs + hashlib |

- vs liboqs 专文：[`qa/2026-10/2026-10-11-SLH-DSA-SHA2-HashF-vs-liboqs.md`](../../qa/2026-10/2026-10-11-SLH-DSA-SHA2-HashF-vs-liboqs.md) · **36/36**  
- SIM ticks：[`qa/2026-10/2026-10-11-SLH-DSA-SHA2六参数单核OneShot矩阵.md`](../../qa/2026-10/2026-10-11-SLH-DSA-SHA2六参数单核OneShot矩阵.md)  
- NPU ΣTD：[`qa/2026-10/2026-10-11-SLH-DSA-SHA2-HashF-NPU-lean矩阵.md`](../../qa/2026-10/2026-10-11-SLH-DSA-SHA2-HashF-NPU-lean矩阵.md) · stamp `sha2_hash_batch_npu_lean_20261011T035835Z`
