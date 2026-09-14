# Ops12 NPU: 编一次 ×30 + Σ Task Duration

- stamp: `ops12_npu30_20260914T061321Z`
- mode: `SKIP_BUILD=1` `RUN_ROUNDS=30` + 每算子 1× lean msprof
- 主指标: **e2e_compute_us = Σ Task Duration**（op_summary）
- 结果: **12/12 PASS**, hang=0, fail=0

| id | Alg | route | rounds | Σ Task Duration (µs) | kernels | host_wall 30r (s) |
|---|---|---|---|---|---|---|
| AK-G | 13 | aiv | 30/30 | **782.560** | 1 | 91 |
| AE-E | 14 | aiv | 30/30 | **1198.180** | 1 | 91 |
| AD-D | 15 | aiv | 30/30 | **320.340** | 1 | 90 |
| AK-K | 16 | aiv | 30/30 | **840.940** | 1 | 91 |
| AE-P | 17 | aiv | 30/30 | **1252.860** | 1 | 91 |
| AD-P | 18 | aiv | 30/30 | **1626.320** | 1 | 91 |
| KG16 | 13 | cann | 30/30 | **579.480** | 1 | 91 |
| EN16 | 14 | cann | 30/30 | **577.320** | 1 | 91 |
| DN16 | 15 | cann | 30/30 | **455.100** | 1 | 86 |
| KK07 | 16 | cann | 30/30 | **683.480** | 1 | 91 |
| EP07 | 17 | cann | 30/30 | **605.540** | 1 | 92 |
| DP07 | 18 | cann | 30/30 | **1095.380** | 1 | 91 |

host_wall 仅作吞吐参考，**不以 wall_sec 为性能口径**。

