# 2026-09-30 · T-MLDSA-65-VERIFY Expand + Host + Device

## Expand
- 影响分析 / 参数卡 Verify 切片 / CT / RG / `C-DSA65-VERIFY-INTERNAL` candidate
- Methodology Reviewer Expand：**PASS**（r1 FAIL→r2；补 Dep* `C-DSA87-PARAM-CARD`+`C-DSA-SIGN-BOUNDARY`）

## Host Probe
- `library/shared/f204_verify_internal_65/`
- `ascendc-tests/probe-f204-aiv-ntt-verify-host-65/`
- ACVP tg10 ×15 · accept=3 reject=12 · **PASS**
- 证据：`/opt/cursor/artifacts/verify-host-65-run.log`
- permit=DENIED；禁 examples/；未改 87 verify-host

## Device Probe
- `ascendc-tests/probe-f204-aiv-ntt-verify-device-65/`（独立 65 树；结构对齐 87 Verify Device；vendor 自 65 Sign Device）
- 默认 E2：`VERIFY_NTT=aiv` + UseHint fuse · `VERIFY_EXP=baseline`
- ACVP tg10 · accept tc139 + reject tc136
- **CPU** accept/reject **PASS**
- **SIM** accept tick **3433926** · reject tick **3123639** · **PASS**
- 证据：`/opt/cursor/artifacts/verify-device-65-cpu.log` · `verify-device-65-sim.log`
- 禁：改 87 `verify-device/`；升 Γ / incubating/stable；未 commit

## 下一刀
（本刀 Device 已绿）NPU / 升 Γ 须用户显式授权
