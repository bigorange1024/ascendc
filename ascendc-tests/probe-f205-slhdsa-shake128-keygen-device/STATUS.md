# STATUS — probe-f205-slhdsa-shake128-keygen-device

**AscendC 实验算子**（非交付）。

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
| 2026-10-08 | keygen | 128f | NPU | **PASS** | wall_sec **3.253** · HiDevLab |
| 2026-10-08 | sign | 128f | NPU | **PASS** | wall_sec **3.055** |
| 2026-10-08 | verify | 128f | NPU | **PASS** | wall_sec **2.853** |
| 2026-10-08 | keygen | 128s | NPU | **PASS** | wall_sec **3.843** |
| 2026-10-08 | sign | 128s | NPU | **PASS** | wall_sec **9.792** |
| 2026-10-08 | verify | 128s | NPU | **PASS** | wall_sec **3.255** |

证据：`/opt/cursor/artifacts/slhdsa_{keygen,wots,sign,verify}_128{f,s}_{cpu,sim}.log` · `slhdsa_cpu_kernel_wall.log` · NPU：[`../../../qa/2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md`](../../../qa/2026-10/2026-10-08-SLH-DSA-NPU正确性矩阵.md) · `qa/artifacts/2026-10-08-slhdsa-npu/`

### SIM 尺度（相对 WOTS leaf0）

| 模式 | tick | wall | vs WOTS tick |
|------|------|------|--------------|
| wots 128f | 3 365 080 | ≈898s | 1× |
| verify 128s | 12 299 918 | ≈3346s | ≈3.7× |
| verify 128f | 34 962 909 | ≈7685s | ≈10.4× |

**快慢**：算法/CPU 亚秒；SIM 慢是标量 SHAKE 放大。Verify SIM **可行**（预算 3h 够）。Sign SIM 未跑：需建 FORS/XMSS auth 全节点，粗估 ≫ Verify（约数十小时量级），有需要再加预算开跑。
