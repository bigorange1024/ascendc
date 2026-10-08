# STATUS — probe-f205-slhdsa-shake-hash-batch

| 项 | 值 |
|----|-----|
| **目的** | E1 Bridge：SLH 形参短消息 batch → C-SHAKE-XOF → 对拍标量 golden |
| **能力 id** | `C-SLHDSA-SHAKE-BATCH-BRIDGE` |
| **设备代码** | `library/shared/shake_xof_kernel` + 本目录 UB 自检 |
| **CPU 孪生** | **PASS**（`SLH_BATCH∈{1,8,35}` · 2026-10-08） |
| **SIM** | **PASS**（同上；Total tick 见下表） |
| **NPU** | 后置（机时已关；`ASCENDC_CASE_SUPPORTS_NPU=0`） |

## SIM Total tick（Ascend910B4）

| SLH_BATCH | Total tick | wall_sec（仅参考） |
|-----------|------------|-------------------|
| 1 | 12220 | ≈2.82 |
| 8 | 63591 | ≈13.87 |
| 35 | 245253 | ≈50.37 |

日志：`/opt/cursor/artifacts/e1-sim-batch{1,8,35}.log`

## 验证

```bash
cd ascendc-tests/probe-f205-slhdsa-shake-hash-batch
for b in 1 8 35; do
  SLH_BATCH=$b bash run.sh -r cpu -v Ascend910B4
  SLH_BATCH=$b bash run.sh -r sim -v Ascend910B4
done
```
