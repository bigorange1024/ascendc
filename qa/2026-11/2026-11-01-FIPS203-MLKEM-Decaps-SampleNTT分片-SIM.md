# 2026-11-01 · FIPS203 ML-KEM Decaps · SampleNTT 多核单用例分片 · SIM

关键字：**KEM_DECAPS_A_SHARD** · SampleNTT · FO 重加密 Â · **1.08–1.25×** · T-f203-204-reuse-f205

## 树

| 参数 | \(k^2\) | 路径 |
|------|--------:|------|
| 512 | 4 | [`exp-…-decaps-…-k2-a-shard`](../../examples/incubating/ml-kem/ml-kem-512/aiv-ntt/exp-fips203-mlkem-kem-decaps-aiv-ntt-k2-a-shard/) |
| 768 | 9 | [`exp-…-decaps-…-k3-a-shard`](../../examples/incubating/ml-kem/ml-kem-768/aiv-ntt/exp-fips203-mlkem-kem-decaps-aiv-ntt-k3-a-shard/) |
| 1024 | 16 | [`exp-…-decaps-…-k4-a-shard`](../../examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-decaps-aiv-ntt-k4-a-shard/) |

## 相位（同 Encaps）

| 相位 | blockDim | 作用 |
|------|--------:|------|
| Prep | 1 | `dk`→ρ（`ek[K·384:]`）写 meta |
| AShard | N | SampleNTT Â 按 `(p·K+j)%N` 分片 |
| Body | 1 | Decrypt+FO+CBD+Encrypt+cmov；**跳过** SampleNTT |

`KEM_DECAPS_A_SHARD=1` 时 `MULTI_INST=N` = **分片核数**（单槽）；关闭时同 stable 多实例。

## CPU

三参数 **base + 最优档**（512@4 / 768@9 / 1024@16）liboqs **全 PASS**（`K max=0`）。

## Decaps Â-shard SIM（Σ Total tick）

| 参数 | 基线 N=1 | 分片 | tick | 倍率 |
|------|--------:|------|-----:|-----:|
| 512 | **1150314** | A@4 | **1067573** | **1.08×** |
| 768 | **1751037** | A@9 | **1491606** | **1.17×** |
| 1024 | **2491888** | A@4 | 2103273 | 1.18× |
| 1024 | 同上 | A@8 | 2025750 | 1.23× |
| 1024 | 同上 | A@16 | **1991797** | **1.25×** |

TSV：`/opt/cursor/artifacts/mlkem-dec-sim.tsv`

## 结论

| 判断 | 内容 |
|------|------|
| Decaps 多核单用例 | **可行**；SIM 弱正收益，弱于 Encaps Â（1.12–1.34×）与 KeyGen Â（1.20–1.59×） |
| 为何更弱 | Body = Decrypt + FO + CBD + NTT/matvec/pack + cmov；分片只砍重加密路径的 Â |
| ρ 来源 | 公钥段，Prep 可在 Decrypt 之前抽出；与 m′/coins 无关 |

## 未做

- NPU T_io  
- cube-ntt  
- Decaps CBD / matvec 分片  
