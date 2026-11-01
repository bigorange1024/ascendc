# Decaps SampleNTT 分片 · ML-KEM-1024

| 开关 | 语义 |
|------|------|
| `KEM_DECAPS_A_SHARD=1` | 单槽；`MULTI_INST=N` = **分片核数** |
| （关） | 与 stable 同：`MULTI_INST=N` = 每核一例完整 Decaps |

## 相位

| 相位 | blockDim | 作用 |
|------|--------:|------|
| Prep | 1 | dk→ρ 写 meta（ρ=ek[K·384:]） |
| AShard | N | SampleNTT Â 按 (p·K+j) % N 分片 |
| Body | 1 | Decrypt+FO+CBD+Encrypt+cmov；跳过 SampleNTT |

## meta GM

64B；前 32B = ρ。
