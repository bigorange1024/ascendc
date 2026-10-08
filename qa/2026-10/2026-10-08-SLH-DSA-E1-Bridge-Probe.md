# 2026-10-08 — SLH-DSA E1 Bridge Probe（`C-SLHDSA-SHAKE-BATCH-BRIDGE`）

关键字：**E1** · **BATCH-BRIDGE** · **SIM** · `probe-f205-slhdsa-shake-hash-batch` · `T-SLHDSA-SHAKE-VEC`

## 命题

SLH 形参短消息（`pk_seed‖ADRS‖m1`=64B → n=16）收成 `SLH_BATCH∈{1,8,35}`，经共享 `RunKernelShakeGeneralUb`（C-SHAKE-XOF / SHAKE256 rate=136）计算；设备 UB 自检 + Host tiny_sha3 + Python hashlib 三方对拍。

## 结果

| 环境 | batch=1 | batch=8 | batch=35 |
|------|---------|---------|----------|
| CPU | PASS | PASS | PASS |
| SIM | PASS · tick **12220** | PASS · tick **63591** | PASS · tick **245253** |

NPU：未跑（HiDevLab 关机；探针 `ASCENDC_CASE_SUPPORTS_NPU=0`）。

## 产物

| 路径 | 说明 |
|------|------|
| [`ascendc-tests/probe-f205-slhdsa-shake-hash-batch/`](../../ascendc-tests/probe-f205-slhdsa-shake-hash-batch/) | 砖块探针 |
| [`STATUS.md`](../../ascendc-tests/probe-f205-slhdsa-shake-hash-batch/STATUS.md) | 验收状态 |
| `/opt/cursor/artifacts/e1-sim-batch{1,8,35}.log` | SIM 运行日志 |

## CT 推进

- `C-SLHDSA-SHAKE-BATCH-BRIDGE` → `tests_ok=true`（仍∈`missing`/M_cert；仅移出 `missing_probe`）
- `missing_probe` 队首 → `C-SLHDSA-WOTS-BATCH-SIM`（E2/E3）
- `|M_cert|` ≠ `|M_probe|`（retrospective：未升 Γ 的 tests_ok 项仍在 missing）
- `permit=DENIED` · `gamma_policy=retrospective` · 不升 Γ

> 同日另有 Expand 纪要；本文件专记 E1 Probe 证据（一日多篇例外）。
