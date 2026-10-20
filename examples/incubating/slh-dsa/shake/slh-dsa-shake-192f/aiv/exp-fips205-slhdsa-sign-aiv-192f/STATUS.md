# STATUS — exp-fips205-slhdsa-sign-aiv-192f

| 项 | 值 |
|----|-----|
| 参数 | SLH-DSA-SHAKE-192f |
| 算子 | sign |
| Launch | AIV_ONLY · `MULTI_INST×BATCH_INST` |
| Golden | liboqs slh_*_internal（shake） |

## 2026-10-20 · XmssNode WOTS_PK_BATCH（单 AIV）

| 项 | 值 |
|----|-----|
| 开关 | `SLH_WOTS_PK_BATCH`；**NPU 默认 ON**，CPU/SIM 默认 OFF |
| 批宽 | `kN=24` · `kLen=51` |
| NPU N1K1 | OFF **675594** → ON **647055** µs（**−4.2%** / 1.044×） |
| stamp | `sign_192f_wots_pk_batch_npu_20261020T092651Z` |
| qa | `qa/2026-10/2026-10-20-FIPS205-Sign-192f-WOTS_PK批.md` |

## 2026-10-19 · 横切实验

- 批宽 `kN=24`，WOTS `Len=51`，`kHtCrossTile=2`（跨槽 Hash 批，不再串行回退）
- CPU：`N=1` × `K∈{1,2,8}` **PASS**
- NPU 吞吐比：见 `qa/2026-10/2026-10-19-SLH-DSA-SHAKE-192横切实验.md`（闸门未过不晋级）
