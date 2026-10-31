# STATUS — exp-fips203-mlkem-kem-encaps-aiv-ntt-k4-a-shard

| 项 | 内容 |
|----|------|
| **customspec** | [`exp-fips203-mlkem-kem-encaps-aiv-ntt-k4-a-shard-实现方案-customspec.md`](exp-fips203-mlkem-kem-encaps-aiv-ntt-k4-a-shard-实现方案-customspec.md) |
| **路线** | aiv-ntt · Encaps SampleNTT 多核单用例（`KEM_ENCAPS_A_SHARD`） |
| **参数组** | ML-KEM-1024（k=4，\(k^2=16\)） |
| **相位** | Prep → AShard(N) → Body；禁 SyncAll |

## 验证计划

```bash
# CPU 正确性
KEM_ENCAPS_A_SHARD=1 MULTI_INST=16 bash run.sh -r cpu -v Ascend910B4
# SIM tick
SIM_DIRECT=1 KEM_ENCAPS_A_SHARD=1 MULTI_INST=16 bash run.sh -r sim -v Ascend910B4
```
