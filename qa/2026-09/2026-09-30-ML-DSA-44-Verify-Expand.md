# 2026-09-30 · T-MLDSA-44-VERIFY Expand（main）

## 命题
- 现行 CT=`T-MLDSA-44-VERIFY` · route=aiv-ntt
- **γ₁=2¹⁷ + γ₂=(q−1)/88 双叉**（挂靠 44-Sign 已证积木；禁挂靠 `C-DSA-ROUNDING`）
- 工作树：**main only**；禁开分支；未授权禁 commit/push

## Expand 产物
- 影响分析：`docs/notes/F204-ML-DSA-44-Verify-参数影响与缺项.md`
- 参数卡 Verify 切片 · pk=1312 · σ=2420 · POLYZ=576 · POLYW1=192
- CT / RG / `C-DSA44-VERIFY-INTERNAL` candidate（tests_ok=false）
- 队首：`C-DSA44-VERIFY-INTERNAL`；`permit=DENIED`
- `rg_validate` OK · `rg-mldsa44-verify.viz.html`

## Probe Host（本轮）
- `library/shared/f204_verify_internal_44/` + `ascendc-tests/probe-f204-aiv-ntt-verify-host-44/`
- ACVP tg8 ×15 · **accept=3 reject=12** · `bash run.sh` **PASS**
- 证据：`/opt/cursor/artifacts/verify-host-44.log`
- `graph.yaml` 已挂 Host evidence；顶层 **tests_ok=true**（Host+Device 齐）
- 禁改 87/65 verify shared/probe；禁 examples/

## 禁硬套
- 禁挂靠 `C-DSA-ROUNDING`（γ₂=/32）
- 禁改 87/65 `f204_verify_internal` / verify 探针冒充 44
- 禁 ExpandMask / Sign rejection 进 Dep*

## MinimalFill
1. VERIFY-INTERNAL Host（ACVP SigVer-44 · tg8）— **Host PASS**
2. VERIFY-INTERNAL Device（Gather aiv-ntt）— **Device PASS**

## Probe Device（`C-DSA44-VERIFY-INTERNAL`）
- 目录：`ascendc-tests/probe-f204-aiv-ntt-verify-device-44/` · NS=`mldsa44_verify_device`
- 默认 E2：Gather fwd+INTT + **标量** UseHint/w1Encode **/88**
- 向量：ACVP tg8 · accept tc108 + reject tc106
- CPU accept/reject **PASS**；SIM accept tick **2102017** · reject **2320635**
- 证据：`/opt/cursor/artifacts/verify-device-44-{cpu,cpu-reject,sim,sim-reject}.log`
- Archive Reviewer：**PASS** → `next=Stop`
- 未改 87/65；未动 `examples/`；**未** commit/push；未升 Γ
