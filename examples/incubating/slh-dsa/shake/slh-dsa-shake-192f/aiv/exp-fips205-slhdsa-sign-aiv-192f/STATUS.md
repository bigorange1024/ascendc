# STATUS — exp-fips205-slhdsa-sign-aiv-192f

| 项 | 值 |
|----|-----|
| 参数 | SLH-DSA-SHAKE-192f |
| 算子 | sign |
| Launch | AIV_ONLY · `MULTI_INST×BATCH_INST` |
| Golden | liboqs slh_*_internal（shake） |

## 2026-10-19 · 横切实验

- 批宽 `kN=24`，WOTS `Len=51`，`kHtCrossTile=2`（跨槽 Hash 批，不再串行回退）
- CPU：`N=1` × `K∈{1,2,8}` **PASS**
- NPU 吞吐比：待上机 msprof（见 `qa/2026-10/2026-10-19-SLH-DSA-SHAKE-192横切实验.md`）
