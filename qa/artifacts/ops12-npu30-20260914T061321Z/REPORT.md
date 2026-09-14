# NPU 算子性能（Σ Task Duration）

- 模式: 编一次 × 正确性 30 轮 + 每算子 1× lean msprof
- 主指标: **Σ Task Duration（µs）**
- 结果: **12/12 PASS**，hang=0

| 算子 | 路线 | rounds | Σ Task Duration (µs) |
|---|---|---|---|
| Alg.13 PKE KeyGen | aiv-ntt | 30/30 | **782.560** |
| Alg.14 Encrypt | aiv-ntt | 30/30 | **1198.180** |
| Alg.15 Decrypt | aiv-ntt | 30/30 | **320.340** |
| Alg.16 KEM KeyGen | aiv-ntt | 30/30 | **840.940** |
| Alg.17 Encaps | aiv-ntt | 30/30 | **1252.860** |
| Alg.18 Decaps | aiv-ntt | 30/30 | **1626.320** |
| Alg.13 PKE KeyGen | cann-ntt | 30/30 | **579.480** |
| Alg.14 Encrypt | cann-ntt | 30/30 | **577.320** |
| Alg.15 Decrypt | cann-ntt | 30/30 | **455.100** |
| Alg.16 KEM KeyGen | cann-ntt | 30/30 | **683.480** |
| Alg.17 Encaps | cann-ntt | 30/30 | **605.540** |
| Alg.18 Decaps | cann-ntt | 30/30 | **1095.380** |
