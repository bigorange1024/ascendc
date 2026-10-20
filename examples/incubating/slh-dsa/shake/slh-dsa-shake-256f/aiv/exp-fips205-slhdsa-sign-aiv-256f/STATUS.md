# STATUS — exp-fips205-slhdsa-sign-aiv-256f

| 项 | 值 |
|----|-----|
| 参数 | SLH-DSA-SHAKE-256f |
| 算子 | sign |
| Launch | AIV_ONLY · `MULTI_INST×BATCH_INST` |
| Golden | liboqs slh_*_internal（shake） |

## 2026-10-20 · XmssNode WOTS_PK_BATCH（单 AIV）

| 项 | 值 |
|----|-----|
| 开关 | `SLH_WOTS_PK_BATCH`；**NPU 默认 ON**，CPU/SIM 默认 OFF |
| 批宽 | `kN=32` · `kLen=67` |
| NPU N1K1 | OFF **1468234** → ON **1364297** µs（**−7.1%**） |
| stamp | `sign_256f_wots_pk_batch_npu_20261020T093453Z` |
| qa | `qa/2026-10/2026-10-20-FIPS205-Sign-256f与stable192-WOTS_PK批.md` |

## 2026-10-19 · 横切实验

- 批宽 `kN=32`，WOTS `Len=67`，`kHtCrossTile=2`
- 见 `qa/2026-10/2026-10-19-SLH-DSA-SHAKE-192横切实验.md`
