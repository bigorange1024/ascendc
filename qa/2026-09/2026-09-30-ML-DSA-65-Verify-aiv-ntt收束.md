# 2026-09-30 · T-MLDSA-65-VERIFY 收束

## Expand
- Reviewer PASS（r1→r2）

## Host
- ACVP tg10 ×15 · accept=3 reject=12 · PASS
- `f204_verify_internal_65` + `probe-f204-aiv-ntt-verify-host-65`

## Device
- `probe-f204-aiv-ntt-verify-device-65` · 默认 E2 Gather+UseHint
- CPU accept/reject PASS
- SIM accept tick **3433926** · reject **3123639**
- 证据：`/opt/cursor/artifacts/verify-device-65-{cpu,sim}.log`

## 收束
- `C-DSA65-VERIFY-INTERNAL` tests_ok=true · gamma=false
- CT `next=Stop` · permit=DENIED · 禁 examples/
- 下一队列刀：`T-MLDSA-44-SIGN` Expand（未开）
