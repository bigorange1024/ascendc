# 2026-09-30 · T-MLDSA-44-SIGN Expand（main）

## 命题
- 现行 CT=`T-MLDSA-44-SIGN` · route=aiv-ntt
- **γ₁=2¹⁷ + γ₂=(q−1)/88 双叉**（≠87/65）
- 工作树：**main only**；禁开分支；未授权禁 commit/push

## Expand 产物
- 影响分析：`docs/notes/F204-ML-DSA-44-Sign-参数影响与缺项.md`
- 参数卡 Sign 切片 · σ=2420 · POLYZ=576 · POLYW1=192
- CT / RG / `C-DSA44-{ROUNDING,EXPAND-A,EXPAND-MASK,SAMPLE-IN-BALL,PACK-SIG,SIGN-INTERNAL}` candidate（tests_ok=false）
- 队首：`C-DSA44-ROUNDING`；`permit=DENIED`

## 禁硬套
- 禁挂靠 `C-DSA-ROUNDING`（γ₂=/32）
- 禁改 87/65 `f204_*` 冒充 44

## ROUNDING Host Probe
- `library/shared/f204_rounding_44/` · γ₂=95232
- `ascendc-tests/probe-f204-aiv-ntt-rounding-44/` · vs MODE=2 vendor · **PASS**
- 证据：`/opt/cursor/artifacts/rounding-44-host.log`

## PACK-SIG Host Probe
- `library/shared/f204_pack_sig_44/` · σ=2420 · γ₁=2¹⁷ · POLYZ=576 · POLYW1=192
- `ascendc-tests/probe-f204-aiv-ntt-pack-sig-44/` · polyz/w1/pack·unpack · **PASS**
- 证据：`/opt/cursor/artifacts/pack-sig-44-host.log`
- Reviewer：**PASS**（r1 FAIL→r2）

## EXPAND-MASK Host Probe
- `library/shared/f204_expand_mask_44/` · γ₁=2¹⁷ · ℓ=4 · POLYZ=576
- `ascendc-tests/probe-f204-aiv-ntt-expand-mask-44/` · vs MODE=2 vendor · **PASS**
- 证据：`/opt/cursor/artifacts/expand-mask-44-host.log`
- Reviewer：**PASS**

## SAMPLE-IN-BALL Host Probe
- `library/shared/f204_sample_in_ball_44/` · τ=39 · ĉ=32
- `ascendc-tests/probe-f204-aiv-ntt-sample-in-ball-44/` · python golden ×20 · **PASS**
- 证据：`/opt/cursor/artifacts/sample-in-ball-44-host.log`
- Reviewer：**PASS**

## EXPAND-A Host Probe
- `library/shared/f204_expand_a_44/` · (4,4)
- `ascendc-tests/probe-f204-aiv-ntt-expand-a-44/` · vs MODE=2 vendor · **PASS**
- 证据：`/opt/cursor/artifacts/expand-a-44-host.log`
- Reviewer：**PASS**

## SIGN-INTERNAL Host Probe
- `library/shared/f204_sign_internal_44/` · σ=2420 · sk=2560
- `ascendc-tests/probe-f204-aiv-ntt-sign-host-44/` · ACVP tg8+tg20 ×30 · **PASS**
- 证据：`/opt/cursor/artifacts/sign-host-44.log`
- Reviewer Host：**PASS**

## SIGN-INTERNAL Device Probe
- `ascendc-tests/probe-f204-aiv-ntt-sign-device-44/` · NS=`mldsa44_sign_device`
- 自 87 sign-device 派生；vendor 表借自 keygen-device-44；**未改** 87/65 / examples/
- 硬差：polyz **9B×64**（γ₁=2¹⁷）· w1 **192B**（γ₂=/88）· ĉ=32 · τ=39 · η=2 · (4,4)
- `SIGN_NTT=aiv`；Gather-INTT 后标量 Decompose /88
- ACVP tg8 tcId=106 · σ=2420
- **CPU PASS** · **SIM PASS** · Total tick **6732003**
- 证据：`/opt/cursor/artifacts/sign-device-44-cpu.log` · `sign-device-44-sim.log`
- 顶层 `C-DSA44-SIGN-INTERNAL.tests_ok=true` · gamma=false
- Archive Reviewer：**PASS** → `next=Stop`
- 下一队列刀：`T-MLDSA-44-VERIFY` Expand（未开）
- 未 commit/push
