# NPU 算子 Σ Task Duration（按路线 / PKE·KEM 分组）

- 口径: **Σ Task Duration（µs）**（lean msprof `op_summary`）
- 模式: 编一次 × 正确性 30 轮 + 每算子 1× lean msprof
- 结果: **12/12 PASS**，hang=0
- 排序: 先按实现路线（cann-ntt → aiv-ntt），同路线内 PKE（Alg.13–15）一组、KEM（Alg.16–18）一组，组内按算法编号

## cann-ntt

| 组别 | 算子 | Σ Task Duration (µs) | rounds |
|---|---|---|---|
| PKE | Alg.13 PKE KeyGen | **579.480** | 30/30 |
| PKE | Alg.14 Encrypt | **577.320** | 30/30 |
| PKE | Alg.15 Decrypt | **455.100** | 30/30 |
| KEM | Alg.16 KEM KeyGen | **683.480** | 30/30 |
| KEM | Alg.17 Encaps | **605.540** | 30/30 |
| KEM | Alg.18 Decaps | **1095.380** | 30/30 |

## aiv-ntt

| 组别 | 算子 | Σ Task Duration (µs) | rounds |
|---|---|---|---|
| PKE | Alg.13 PKE KeyGen | **782.560** | 30/30 |
| PKE | Alg.14 Encrypt | **1198.180** | 30/30 |
| PKE | Alg.15 Decrypt | **320.340** | 30/30 |
| KEM | Alg.16 KEM KeyGen | **840.940** | 30/30 |
| KEM | Alg.17 Encaps | **1252.860** | 30/30 |
| KEM | Alg.18 Decaps | **1626.320** | 30/30 |

## 同算子双路线对照

| 组别 | 算子 | cann-ntt (µs) | aiv-ntt (µs) |
|---|---|---|---|
| PKE | Alg.13 PKE KeyGen | **579.480** | **782.560** |
| PKE | Alg.14 Encrypt | **577.320** | **1198.180** |
| PKE | Alg.15 Decrypt | **455.100** | **320.340** |
| KEM | Alg.16 KEM KeyGen | **683.480** | **840.940** |
| KEM | Alg.17 Encaps | **605.540** | **1252.860** |
| KEM | Alg.18 Decaps | **1095.380** | **1626.320** |

