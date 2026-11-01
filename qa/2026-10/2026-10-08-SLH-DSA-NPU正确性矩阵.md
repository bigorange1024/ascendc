# 2026-10-08 — SLH-DSA NPU 正确性 + lean Σ Task Duration

关键字：**SLH-DSA-SHAKE-128s/f** · **正确性 6/6** · **lean ΣTD 6/6** · HiDevLab · **非交付** · **禁 wall_sec**

## 范围

| 项 | 内容 |
|----|------|
| 探针 | `probe-f205-slhdsa-shake-device`（旧名 `…-shake128-keygen-device`，2026-10-08 重命名） |
| 矩阵 | 128f/128s × keygen/sign/verify |
| 平台 | HiDevLab · `SOC=Ascend910B3` · `ASCEND_DEVICE_ID=0` |
| 采集 | [`scripts/hidevlab/slhdsa_npu_lean_taskdur.sh`](../../scripts/hidevlab/slhdsa_npu_lean_taskdur.sh) |
| stamp | `slhdsa_npu_lean_20261008T094652Z` · `SLHDSA_LEAN_DONE pass=6 fail=0` |

**主口径**：`msprof --application` → `op_summary*.csv` 的 **Σ Task Duration（µs）**；吞吐 = `1e6 / ΣTD`（N=1）。**不用** host `[wall_sec]`。

## 正确性

6/6 PASS（vs liboqs golden；`ASCENDC_CASE_SUPPORTS_NPU=1`）。同日另有 SHAKE toys NPU 2/2（环境修好后）。

## lean Σ Task Duration（单实例）

| param | mode | status | ΣTD (µs) | op/s |
|-------|------|--------|---------:|------:|
| 128f | keygen | PASS | 13166.823 | 75.948 |
| 128f | sign | PASS | 311788.270 | 3.207 |
| 128f | verify | PASS | 18308.606 | 54.619 |
| 128s | keygen | PASS | 842089.245 | 1.188 |
| 128s | sign | PASS | 6482019.070 | 0.154 |
| 128s | verify | PASS | 6454.429 | 154.932 |

**解读（实验探针，非交付）**：标量 SHAKE 路径下 Sign 最重（128s ≈ 6.48 s 设备 Task Duration）；Verify 相对轻。不计入 `pqc_operators_perf_910B3.md` stable 表。

## 证据

- 远端：`/workspace/user_data/slhdsa_npu_lean_20261008T094652Z/`
- 本地：[`../artifacts/2026-10-08-slhdsa-npu-lean/`](../artifacts/2026-10-08-slhdsa-npu-lean/) · `/opt/cursor/artifacts/slhdsa-npu-lean-20261008T094652Z/`
- 探针 STATUS：[`../../ascendc-tests/probe-f205-slhdsa-shake-device/STATUS.md`](../../ascendc-tests/probe-f205-slhdsa-shake-device/STATUS.md)
