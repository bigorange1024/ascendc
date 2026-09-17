# stable Ops12 NPU ×10 + Σ Task Duration
- stamp: stable_ops12_npu10_20260917T074208Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- policy: **build once** then SKIP_BUILD; correctness RUN_ROUNDS≤10; **no roundtrip this driver**（先正确性+Task Duration）
- perf: 每算子 1× lean msprof；主指标 e2e_compute_us = Σ Task Duration
- git: 766ea37 cursor/kem-2launch-sticky-1534

===== kk-cube begin 2026-09-17T15:42:13+08:00 =====
- **kk-cube** Alg.16 cube: **PASS** rounds=10/10 hang=0 host_wall=86s ΣTaskDuration=680.560 us (span=680.560, kernels=1)
[round] 2/9 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 3/9 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 4/9 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 5/9 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 6/9 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 7/9 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 8/9 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 9/9 PASS
[SUCCESS] KK07-kem-keygen-1launch (npu) rounds=9/9 exit=0 + ek/dk_kem≡liboqs max=0 + host_launch=1
source=op_summary_20260917154346.csv
E2E_COMPUTE_US=680.560  # Σ Task Duration 主指标
E2E_SPAN_US=680.560
n_kernels=1
task_dur_us=680.560
task_span_us=680.560
k0=kk_fused_1 duration_us=680.560 wait_us=0.000

===== ep-cube begin 2026-09-17T15:43:50+08:00 =====
- **ep-cube** Alg.17 cube: **PASS** rounds=10/10 hang=0 host_wall=91s ΣTaskDuration=603.460 us (span=603.460, kernels=1)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[round] 6/9 PASS
[liboqs_kem_vs] PASS c max=0 (1568 bytes)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[round] 7/9 PASS
[liboqs_kem_vs] PASS c max=0 (1568 bytes)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[round] 8/9 PASS
[liboqs_kem_vs] PASS c max=0 (1568 bytes)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[round] 9/9 PASS
[SUCCESS] EP07-encaps-1launch (npu) rounds=9/9 exit=0 + c/K≡liboqs max=0 + host_launch=1
source=op_summary_20260917154528.csv
E2E_COMPUTE_US=603.460  # Σ Task Duration 主指标
E2E_SPAN_US=603.460
n_kernels=1
task_dur_us=603.460
task_span_us=603.460
k0=enc_fused_1 duration_us=603.460 wait_us=0.000

===== dp-cube begin 2026-09-17T15:45:31+08:00 =====
- **dp-cube** Alg.18 cube: **PASS** rounds=10/10 hang=0 host_wall=134s ΣTaskDuration=1097.700 us (span=1097.700, kernels=1)
[liboqs_kem_vs] PASS K(decaps) max=0 (32 bytes)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 5/9 PASS
[liboqs_kem_vs] PASS K(decaps) max=0 (32 bytes)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 6/9 PASS
[liboqs_kem_vs] PASS K(decaps) max=0 (32 bytes)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 7/9 PASS
[liboqs_kem_vs] PASS K(decaps) max=0 (32 bytes)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 8/9 PASS
[liboqs_kem_vs] PASS K(decaps) max=0 (32 bytes)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 9/9 PASS
[SUCCESS] DP07-decaps-1launch (npu) rounds=9/9
source=op_summary_20260917154754.csv
E2E_COMPUTE_US=1097.700  # Σ Task Duration 主指标
E2E_SPAN_US=1097.700
n_kernels=1
task_dur_us=1097.700
task_span_us=1097.700
k0=dp07_decaps_fused_1 duration_us=1097.700 wait_us=0.000

===== kg-aiv begin 2026-09-17T15:47:55+08:00 =====
- **kg-aiv** Alg.13 aiv: **PASS** rounds=10/10 hang=0 host_wall=50s ΣTaskDuration=781.800 us (span=781.800, kernels=1)
[AK-G] dk_pke vs liboqs max=0 mism_bytes=0
[PASS] AK-G ek/dk ≡ liboqs max=0
[round] 6/9 PASS
[AK-G] ek_pke vs liboqs max=0 mism_bytes=0
[AK-G] dk_pke vs liboqs max=0 mism_bytes=0
[PASS] AK-G ek/dk ≡ liboqs max=0
[round] 7/9 PASS
[AK-G] ek_pke vs liboqs max=0 mism_bytes=0
[AK-G] dk_pke vs liboqs max=0 mism_bytes=0
[PASS] AK-G ek/dk ≡ liboqs max=0
[round] 8/9 PASS
[AK-G] ek_pke vs liboqs max=0 mism_bytes=0
[AK-G] dk_pke vs liboqs max=0 mism_bytes=0
[PASS] AK-G ek/dk ≡ liboqs max=0
[round] 9/9 PASS
[SUCCESS] AK-G-pke-keygen (npu) rounds=9/9
source=op_summary_20260917154851.csv
E2E_COMPUTE_US=781.800  # Σ Task Duration 主指标
E2E_SPAN_US=781.800
n_kernels=1
task_dur_us=781.800
task_span_us=781.800
k0=aiv_pke_keygen duration_us=781.800 wait_us=0.000

===== enc-aiv begin 2026-09-17T15:48:55+08:00 =====
- **enc-aiv** Alg.14 aiv: **PASS** rounds=10/10 hang=0 host_wall=54s ΣTaskDuration=1197.180 us (span=1197.180, kernels=1)
[AE-E] c vs liboqs max=0 mism_bytes=0
[PASS] AE-E c ≡ liboqs max=0
[round] 5/9 PASS
[AE-E] c vs liboqs max=0 mism_bytes=0
[PASS] AE-E c ≡ liboqs max=0
[round] 6/9 PASS
[AE-E] c vs liboqs max=0 mism_bytes=0
[PASS] AE-E c ≡ liboqs max=0
[round] 7/9 PASS
[AE-E] c vs liboqs max=0 mism_bytes=0
[PASS] AE-E c ≡ liboqs max=0
[round] 8/9 PASS
[AE-E] c vs liboqs max=0 mism_bytes=0
[PASS] AE-E c ≡ liboqs max=0
[round] 9/9 PASS
[SUCCESS] AE-E-encrypt (npu) rounds=9/9
source=op_summary_20260917154956.csv
E2E_COMPUTE_US=1197.180  # Σ Task Duration 主指标
E2E_SPAN_US=1197.180
n_kernels=1
task_dur_us=1197.180
task_span_us=1197.180
k0=aiv_encrypt duration_us=1197.180 wait_us=0.000

===== dec-aiv begin 2026-09-17T15:49:59+08:00 =====
- **dec-aiv** Alg.15 aiv: **PASS** rounds=10/10 hang=0 host_wall=49s ΣTaskDuration=321.000 us (span=321.000, kernels=1)
[AD-D] m vs liboqs max=0 mism_bytes=0
[PASS] AD-D m ≡ liboqs max=0
[round] 5/9 PASS
[AD-D] m vs liboqs max=0 mism_bytes=0
[PASS] AD-D m ≡ liboqs max=0
[round] 6/9 PASS
[AD-D] m vs liboqs max=0 mism_bytes=0
[PASS] AD-D m ≡ liboqs max=0
[round] 7/9 PASS
[AD-D] m vs liboqs max=0 mism_bytes=0
[PASS] AD-D m ≡ liboqs max=0
[round] 8/9 PASS
[AD-D] m vs liboqs max=0 mism_bytes=0
[PASS] AD-D m ≡ liboqs max=0
[round] 9/9 PASS
[SUCCESS] AD-D-decrypt (npu) rounds=9/9
source=op_summary_20260917155054.csv
E2E_COMPUTE_US=321.000  # Σ Task Duration 主指标
E2E_SPAN_US=321.000
n_kernels=1
task_dur_us=321.000
task_span_us=321.000
k0=aiv_decrypt duration_us=321.000 wait_us=0.000

===== kk-aiv begin 2026-09-17T15:50:58+08:00 =====
- **kk-aiv** Alg.16 aiv: **PASS** rounds=10/10 hang=0 host_wall=52s ΣTaskDuration=838.840 us (span=838.840, kernels=1)
[AK-K] dk_kem vs liboqs max=0 mism_bytes=0
[PASS] AK-K ek/dk ≡ liboqs max=0
[round] 6/9 PASS
[AK-K] ek_kem vs liboqs max=0 mism_bytes=0
[AK-K] dk_kem vs liboqs max=0 mism_bytes=0
[PASS] AK-K ek/dk ≡ liboqs max=0
[round] 7/9 PASS
[AK-K] ek_kem vs liboqs max=0 mism_bytes=0
[AK-K] dk_kem vs liboqs max=0 mism_bytes=0
[PASS] AK-K ek/dk ≡ liboqs max=0
[round] 8/9 PASS
[AK-K] ek_kem vs liboqs max=0 mism_bytes=0
[AK-K] dk_kem vs liboqs max=0 mism_bytes=0
[PASS] AK-K ek/dk ≡ liboqs max=0
[round] 9/9 PASS
[SUCCESS] AK-K-kem-keygen (npu) rounds=9/9
source=op_summary_20260917155159.csv
E2E_COMPUTE_US=838.840  # Σ Task Duration 主指标
E2E_SPAN_US=838.840
n_kernels=1
task_dur_us=838.840
task_span_us=838.840
k0=aiv_kem_keygen duration_us=838.840 wait_us=0.000

===== ep-aiv begin 2026-09-17T15:52:00+08:00 =====
- **ep-aiv** Alg.17 aiv: **PASS** rounds=10/10 hang=0 host_wall=55s ΣTaskDuration=1252.360 us (span=1252.360, kernels=1)
[AE-P] c vs liboqs max=0 mism_bytes=0
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 5/9 PASS
[AE-P] c vs liboqs max=0 mism_bytes=0
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 6/9 PASS
[AE-P] c vs liboqs max=0 mism_bytes=0
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 7/9 PASS
[AE-P] c vs liboqs max=0 mism_bytes=0
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 8/9 PASS
[AE-P] c vs liboqs max=0 mism_bytes=0
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 9/9 PASS
[SUCCESS] AE-P-encaps (npu) rounds=9/9
source=op_summary_20260917155302.csv
E2E_COMPUTE_US=1252.360  # Σ Task Duration 主指标
E2E_SPAN_US=1252.360
n_kernels=1
task_dur_us=1252.360
task_span_us=1252.360
k0=aiv_encaps duration_us=1252.360 wait_us=0.000

===== dp-aiv begin 2026-09-17T15:53:06+08:00 =====
- **dp-aiv** Alg.18 aiv: **PASS** rounds=10/10 hang=0 host_wall=63s ΣTaskDuration=1627.720 us (span=1627.720, kernels=1)
[AD-P] K vs liboqs max=0 mism_bytes=0
[PASS] AD-P K ≡ liboqs max=0
[round] 5/9 PASS
[AD-P] K vs liboqs max=0 mism_bytes=0
[PASS] AD-P K ≡ liboqs max=0
[round] 6/9 PASS
[AD-P] K vs liboqs max=0 mism_bytes=0
[PASS] AD-P K ≡ liboqs max=0
[round] 7/9 PASS
[AD-P] K vs liboqs max=0 mism_bytes=0
[PASS] AD-P K ≡ liboqs max=0
[round] 8/9 PASS
[AD-P] K vs liboqs max=0 mism_bytes=0
[PASS] AD-P K ≡ liboqs max=0
[round] 9/9 PASS
[SUCCESS] AD-P-decaps (npu) rounds=9/9
source=op_summary_20260917155415.csv
E2E_COMPUTE_US=1627.720  # Σ Task Duration 主指标
E2E_SPAN_US=1627.720
n_kernels=1
task_dur_us=1627.720
task_span_us=1627.720
k0=aiv_decaps duration_us=1627.720 wait_us=0.000


## Totals
pass=9 fail=0 hang=0 rounds=10

```
id	alg	route	status	hang	pass_rounds	rounds	host_wall_s	task_dur_us	task_span_us	n_kernels	log
kk-cube	16	cube	PASS	0	10	10	86	680.560	680.560	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/kk-cube.log
ep-cube	17	cube	PASS	0	10	10	91	603.460	603.460	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/ep-cube.log
dp-cube	18	cube	PASS	0	10	10	134	1097.700	1097.700	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/dp-cube.log
kg-aiv	13	aiv	PASS	0	10	10	50	781.800	781.800	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/kg-aiv.log
enc-aiv	14	aiv	PASS	0	10	10	54	1197.180	1197.180	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/enc-aiv.log
dec-aiv	15	aiv	PASS	0	10	10	49	321.000	321.000	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/dec-aiv.log
kk-aiv	16	aiv	PASS	0	10	10	52	838.840	838.840	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/kk-aiv.log
ep-aiv	17	aiv	PASS	0	10	10	55	1252.360	1252.360	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/ep-aiv.log
dp-aiv	18	aiv	PASS	0	10	10	63	1627.720	1627.720	1	/mnt/workspace/stable_ops12_npu10_20260917T074208Z/dp-aiv.log
```
