# STATUS — probe-f205-slhdsa-shake-device

**AscendC 实验算子**（非交付）。参数/模式由 `SLH_PARAM` / `SLH_MODE` 选择；目录名不钉死参数组。

| 日期 | 模式 | 参数 | 环境 | 结果 | 备注 |
|------|------|------|------|------|------|
| 2026-10-06 | keygen | 128f | CPU | **PASS** | vs liboqs `slh_keygen_internal` |
| 2026-10-06 | keygen | 128s | CPU | **PASS** | vs liboqs |
| 2026-10-06 | wots | 128f | CPU | **PASS** | WOTS leaf0 |
| 2026-10-06 | wots | 128f | SIM | **PASS** | tick **3365080** · wall≈898s |
| 2026-10-06 | keygen | 128f | SIM | **TIMEOUT** | 600s 预算不足（全量 XMSS） |
| 2026-10-06 | sign | 128f | CPU | **PASS** | σ=17088 · 核墙钟 **≈0.21s** |
| 2026-10-06 | verify | 128f | CPU | **PASS** | accept · 核墙钟 **≈0.21s** |
| 2026-10-06 | sign | 128s | CPU | **PASS** | σ=7856 · 核墙钟 **≈0.81s** |
| 2026-10-06 | verify | 128s | CPU | **PASS** | accept · 核墙钟 **≈0.21s** |
| 2026-10-06 | verify | 128f | SIM | **PASS** | tick **34962909** · wall≈**7685s**（≈2.1h） |
| 2026-10-06 | verify | 128s | SIM | **PASS** | tick **12299918** · wall≈**3346s**（≈56min） |
| 2026-10-08 | keygen | 128f | NPU | **PASS** | ΣTD **13166.823** µs · ops/s≈75.9 |
| 2026-10-08 | sign | 128f | NPU | **PASS** | ΣTD **311788.270** µs · ops/s≈3.21 |
| 2026-10-08 | verify | 128f | NPU | **PASS** | ΣTD **18308.606** µs · ops/s≈54.6 |
| 2026-10-08 | keygen | 128s | NPU | **PASS** | ΣTD **842089.245** µs · ops/s≈1.19 |
| 2026-10-08 | sign | 128s | NPU | **PASS** | ΣTD **6482019.070** µs · ops/s≈0.154 |
| 2026-10-08 | verify | 128s | NPU | **PASS** | ΣTD **6454.429** µs · ops/s≈154.9 |
| 2026-10-09 | sign | 128f/s | CPU | **PASS** | E5b/c：`SLH_FORS_PRF_BATCH`+`SLH_WOTS_PK_BATCH` vs liboqs |
| 2026-10-09 | keygen/wots/verify | 128f | CPU | **PASS** | 同上批开关 |
| 2026-10-09 | wots | 128f | SIM | **PASS** | 见根因：标量 OneShot **2995101** 快于 ProcessInline 批 |

证据：CPU/SIM 见既有 artifacts；NPU lean ΣTD：[`../../../qa/2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md`](../../../qa/2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md) · stamp `slhdsa_npu_lean_20261008T094652Z`（**禁 wall_sec**）  
E5b/c：[`../../../qa/2026-10/2026-10-09-SLH-DSA-E5bc-device挂批.md`](../../../qa/2026-10/2026-10-09-SLH-DSA-E5bc-device挂批.md)  
**性能根因**：[`../../../qa/2026-10/2026-10-09-SLH-DSA-WOTS批变慢根因.md`](../../../qa/2026-10/2026-10-09-SLH-DSA-WOTS批变慢根因.md)  
**最优路径**：[`../../../qa/2026-10/2026-10-09-SLH-DSA-最优哈希路径结论.md`](../../../qa/2026-10/2026-10-09-SLH-DSA-最优哈希路径结论.md) · OneShot+`PermuteFast` · **SIM/CPU** 批开关默认 OFF；**NPU 128/192/256** `SLH_WOTS_PK_BATCH` 默认 ON（2026-10-20）

### MULTI_INST meta@32（2026-10-11）

NPU `MULTI_INST≥2` 禁标量写 `meta[3]`；设备槽 **32B** + `WriteMetaSlot32`（UB→GM DataCopy）。  
纪要：[`../../../qa/2026-10/2026-10-11-SLH-DSA-SHAKE-MULTI_INST-meta32.md`](../../../qa/2026-10/2026-10-11-SLH-DSA-SHAKE-MULTI_INST-meta32.md)。  
**Canonical 四文件**（改后须同步到本探针 + incubating/stable 全部 shake 128s/128f kg/sign/verify）：  
`examples/stable/slh-dsa/shake/slh-dsa-shake-128s/aiv/stable-fips205-slhdsa-verify-aiv-128s/{aiv_slh_keygen.cpp,main.cpp,gen_data.py,verify_result.py}`  
（本探针 `gen_data.py` 仅 `REPO=parents[1]` 例外。）

### SIM 尺度（相对 WOTS leaf0）

| 模式 | tick | wall | vs WOTS tick |
|------|------|------|--------------|
| wots 128f | 3 365 080 | ≈898s | 1× |
| verify 128s | 12 299 918 | ≈3346s | ≈3.7× |
| verify 128f | 34 962 909 | ≈7685s | ≈10.4× |

**快慢**：算法/CPU 亚秒；SIM 慢是标量 SHAKE 放大。Verify SIM **可行**（预算 3h 够）。Sign SIM 未跑：需建 FORS/XMSS auth 全节点，粗估 ≫ Verify（约数十小时量级），有需要再加预算开跑。
