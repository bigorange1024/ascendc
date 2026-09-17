# stable Ops12 ×12 NPU 验收（2026-09-17）

- 平台：CANNLab Ascend910B3 · ASCEND_DEVICE_ID=0 · CANNLAB=1
- 策略：每算子编 1 次 + SKIP_BUILD 正确性 10 轮 + 1× lean msprof；本轮无 roundtrip
- batch1（PKE cube）：`stable_ops12_npu10_20260917T073525Z`
- batch2（KEM cube + 全 aiv）：`stable_ops12_npu10_20260917T074208Z`（中途修 aarch64 `liboqs_kem_ref`）

## 结论
- **pass=12/12** · hang=0 · fail=0
- 正确性 10/10 轮全绿；无运行时卡死

## Σ Task Duration（µs）

| id | Alg | route | status | rounds | Σ Task Duration (µs) | host_wall (s) |
|----|-----|-------|--------|--------|---------------------:|--------------:|
| kg-cube | 13 | cube | **PASS** | 10/10 | **578.980** | 81 |
| enc-cube | 14 | cube | **PASS** | 10/10 | **574.600** | 85 |
| dec-cube | 15 | cube | **PASS** | 10/10 | **454.360** | 44 |
| kk-cube | 16 | cube | **PASS** | 10/10 | **680.560** | 86 |
| ep-cube | 17 | cube | **PASS** | 10/10 | **603.460** | 91 |
| dp-cube | 18 | cube | **PASS** | 10/10 | **1097.700** | 134 |
| kg-aiv | 13 | aiv | **PASS** | 10/10 | **781.800** | 50 |
| enc-aiv | 14 | aiv | **PASS** | 10/10 | **1197.180** | 54 |
| dec-aiv | 15 | aiv | **PASS** | 10/10 | **321.000** | 49 |
| kk-aiv | 16 | aiv | **PASS** | 10/10 | **838.840** | 52 |
| ep-aiv | 17 | aiv | **PASS** | 10/10 | **1252.360** | 55 |
| dp-aiv | 18 | aiv | **PASS** | 10/10 | **1627.720** | 63 |

## 对照 incubating×10（同日更早）

| id | stable Σus | incubating Σus | Δ |
|----|------------:|---------------:|----:|
| kg-cube | 578.980 | 580.132 | -1.152 |
| enc-cube | 574.600 | 574.352 | +0.248 |
| dec-cube | 454.360 | 453.989 | +0.371 |
| kk-cube | 680.560 | 681.114 | -0.554 |
| ep-cube | 603.460 | 604.092 | -0.632 |
| dp-cube | 1097.700 | 1098.462 | -0.762 |
| kg-aiv | 781.800 | 781.775 | +0.025 |
| enc-aiv | 1197.180 | 1198.524 | -1.344 |
| dec-aiv | 321.000 | 320.466 | +0.534 |
| kk-aiv | 838.840 | 838.737 | +0.103 |
| ep-aiv | 1252.360 | 1253.065 | -0.705 |
| dp-aiv | 1627.720 | 1628.072 | -0.352 |

主指标：e2e_compute_us = Σ Task Duration（lean `op_summary`）；禁止用 host wall 填性能栏。

产物：`qa/artifacts/stable-ops12-npu10-20260917/`
