# STATUS — probe-f205-slhdsa-sha2-device

**AscendC 实验算子**（非交付）。FIPS 205 **SLH-DSA-SHA2** 六参数；哈希走 `library/shared/sha2_kernel/`。

| 日期 | 模式 | 参数 | 环境 | 结果 | 备注 |
|------|------|------|------|------|------|
| 2026-10-11 | wots | 六组 | CPU | **PASS** | vs liboqs |
| 2026-10-11 | keygen | 六组 | CPU | **PASS** | vs liboqs |
| 2026-10-11 | sign | 六组 | CPU | **PASS** | vs liboqs `slh_sign_internal` |
| 2026-10-11 | verify | 六组 | CPU | **PASS** | accept |
| 2026-10-11 | wots | 128s | SIM | **PASS** | tick **3437291** |
| 2026-10-11 | wots | 128f | SIM | **PASS** | tick **3438043** |
| 2026-10-11 | wots | 192s | SIM | **PASS** | tick **5219363** |
| 2026-10-11 | wots | 192f | SIM | **PASS** | tick **5231296** |
| 2026-10-11 | wots | 256s | SIM | **PASS** | tick **7484271** |
| 2026-10-11 | wots | 256f | SIM | **PASS** | tick **7484203** |

专文：[`../../../qa/2026-10/2026-10-11-SLH-DSA-SHA2六参数用例矩阵.md`](../../../qa/2026-10/2026-10-11-SLH-DSA-SHA2六参数用例矩阵.md)

### SIM 修复摘要

1. `HashHMsg` 拆 256/512 + volatile `ToInt`/`MGF1` ctr → 消 `i64=bswap`
2. Sign/Verify 分段 GM I/O → 消 32KB 栈溢出（σ_max=49856）
