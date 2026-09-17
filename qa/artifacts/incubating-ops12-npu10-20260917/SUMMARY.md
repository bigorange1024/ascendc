# incubating Ops12 ×12 NPU 验收（2026-09-17）

- 平台：CANNLab Ascend910B3 · ASCEND_DEVICE_ID=0
- 策略：每算子编 1 次 + SKIP_BUILD 正确性 10 轮 + 1× lean msprof；无 roundtrip
- cube 批次：incubating_ops12_npu10_20260917T030249Z
- aiv 批次：incubating_ops12_npu10_20260917T031823Z（首轮 aiv 因 ASCENDC_CASE_SUPPORTS_NPU=0 被拒，修 flag 后重跑）

## 结论
- **pass=12/12** · hang=0 · fail=0
- 无运行时卡死；正确性 10/10 轮全绿 → **可进入 stable 准备**

## Σ Task Duration（µs）

| id | Alg | route | status | rounds | Σ Task Duration (µs) | host_wall (s) |
|----|-----|-------|--------|--------|---------------------:|--------------:|
| kg-cube | 13 | cube | **PASS** | 10/10 | **580.132** | 78 |
| enc-cube | 14 | cube | **PASS** | 10/10 | **574.352** | 86 |
| dec-cube | 15 | cube | **PASS** | 10/10 | **453.989** | 44 |
| kk-cube | 16 | cube | **PASS** | 10/10 | **681.114** | 85 |
| ep-cube | 17 | cube | **PASS** | 10/10 | **604.092** | 88 |
| dp-cube | 18 | cube | **PASS** | 10/10 | **1098.462** | 133 |
| kg-aiv | 13 | aiv | **PASS** | 10/10 | **781.775** | 51 |
| enc-aiv | 14 | aiv | **PASS** | 10/10 | **1198.524** | 53 |
| dec-aiv | 15 | aiv | **PASS** | 10/10 | **320.466** | 48 |
| kk-aiv | 16 | aiv | **PASS** | 10/10 | **838.737** | 51 |
| ep-aiv | 17 | aiv | **PASS** | 10/10 | **1253.065** | 55 |
| dp-aiv | 18 | aiv | **PASS** | 10/10 | **1628.072** | 61 |

## lean 产物路径
- cube：`/opt/cursor/artifacts/incubating_ops12_npu10/cube/lean/<id>/`
- aiv：`/opt/cursor/artifacts/incubating_ops12_npu10/aiv/lean/<id>/`
- 每目录含 `op_summary*.csv` · `E2E.txt` · `taskdur.env`
