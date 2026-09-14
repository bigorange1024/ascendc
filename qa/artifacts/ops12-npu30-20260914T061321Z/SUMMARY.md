# Ops12 NPU ×30 + Σ Task Duration
- stamp: ops12_npu30_20260914T061321Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- build: SKIP_BUILD=1（复用已有 bin = 编一次）；正确性 RUN_ROUNDS=30
- perf: 每算子 1× lean msprof；主指标 e2e_compute_us = Σ Task Duration

===== KG16 begin 2026-09-14T14:13:21+08:00 =====
- **KG16** Alg.13 cann: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=579.480 us (span=579.480, kernels=1)
[round] 25/30 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 26/30 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 27/30 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 28/30 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 29/30 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 30/30 PASS
[SUCCESS] KG16-pke-keygen-1launch (npu) rounds=30/30 exit=0 + ek/dk≡liboqs max=0 + host_launch=1
source=op_statistic_20260914141457.csv
E2E_COMPUTE_US=579.480  # Σ Task Duration 主指标
E2E_SPAN_US=579.480
n_kernels=1
task_dur_us=579.480
task_span_us=579.480
k0=kg_fused_1 duration_us=579.480 wait_us=0.000

===== KK07 begin 2026-09-14T14:15:01+08:00 =====
- **KK07** Alg.16 cann: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=683.480 us (span=683.480, kernels=1)
[round] 25/30 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 26/30 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 27/30 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 28/30 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 29/30 PASS
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/mnt/workspace/ascendc/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 30/30 PASS
[SUCCESS] KK07-kem-keygen-1launch (npu) rounds=30/30 exit=0 + ek/dk_kem≡liboqs max=0 + host_launch=1
source=op_statistic_20260914141639.csv
E2E_COMPUTE_US=683.480  # Σ Task Duration 主指标
E2E_SPAN_US=683.480
n_kernels=1
task_dur_us=683.480
task_span_us=683.480
k0=kk_fused_1 duration_us=683.480 wait_us=0.000

===== EN16 begin 2026-09-14T14:16:43+08:00 =====
- **EN16** Alg.14 cann: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=577.320 us (span=577.320, kernels=1)
[c] HARD PASS max=0
[round] 27/30 PASS
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[round] 28/30 PASS
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[round] 29/30 PASS
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[round] 30/30 PASS
[SUCCESS] EN16-encrypt-1launch (npu) rounds=30/30 exit=0 + c≡liboqs max=0 + host_launch=1
source=op_statistic_20260914061824.csv
E2E_COMPUTE_US=577.320  # Σ Task Duration 主指标
E2E_SPAN_US=577.320
n_kernels=1
task_dur_us=577.320
task_span_us=577.320
k0=enc_fused_1 duration_us=577.320 wait_us=0.000

===== EP07 begin 2026-09-14T14:18:24+08:00 =====
- **EP07** Alg.17 cann: **PASS** rounds=30/30 hang=0 host_wall=92s ΣTaskDuration=605.540 us (span=605.540, kernels=1)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[round] 28/30 PASS
[liboqs_kem_vs] PASS c max=0 (1568 bytes)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[round] 29/30 PASS
[liboqs_kem_vs] PASS c max=0 (1568 bytes)
[liboqs_kem_vs] PASS K max=0 (32 bytes)
[EP07] HARD PASS c/K vs liboqs Encaps max=0
[round] 30/30 PASS
[SUCCESS] EP07-encaps-1launch (npu) rounds=30/30 exit=0 + c/K≡liboqs max=0 + host_launch=1
source=op_statistic_20260914142005.csv
E2E_COMPUTE_US=605.540  # Σ Task Duration 主指标
E2E_SPAN_US=605.540
n_kernels=1
task_dur_us=605.540
task_span_us=605.540
k0=enc_fused_1 duration_us=605.540 wait_us=0.000

===== DN16 begin 2026-09-14T14:20:06+08:00 =====
- **DN16** Alg.15 cann: **PASS** rounds=30/30 hang=0 host_wall=86s ΣTaskDuration=455.100 us (span=455.100, kernels=1)
[round] 25/30 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 26/30 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 27/30 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 28/30 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 29/30 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 30/30 PASS
[SUCCESS] DN16-decrypt-1launch (npu) rounds=30/30
source=op_statistic_20260914142140.csv
E2E_COMPUTE_US=455.100  # Σ Task Duration 主指标
E2E_SPAN_US=455.100
n_kernels=1
task_dur_us=455.100
task_span_us=455.100
k0=dn16_decrypt_fused_custom duration_us=455.100 wait_us=0.000

===== DP07 begin 2026-09-14T14:21:41+08:00 =====
- **DP07** Alg.18 cann: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=1095.380 us (span=1095.380, kernels=1)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 27/30 PASS
[liboqs_kem_vs] PASS K(decaps) max=0 (32 bytes)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 28/30 PASS
[liboqs_kem_vs] PASS K(decaps) max=0 (32 bytes)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 29/30 PASS
[liboqs_kem_vs] PASS K(decaps) max=0 (32 bytes)
[DP07] HARD PASS K vs liboqs Decaps max=0
[round] 30/30 PASS
[SUCCESS] DP07-decaps-1launch (npu) rounds=30/30
source=op_summary_20260914142321.csv
E2E_COMPUTE_US=1095.380  # Σ Task Duration 主指标
E2E_SPAN_US=1095.380
n_kernels=1
task_dur_us=1095.380
task_span_us=1095.380
k0=dp07_decaps_fused_1 duration_us=1095.380 wait_us=0.000

===== AK-G begin 2026-09-14T14:23:22+08:00 =====
- **AK-G** Alg.13 aiv: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=782.560 us (span=782.560, kernels=1)
[AK-G] dk_pke vs liboqs max=0 mism_bytes=0
[PASS] AK-G ek/dk ≡ liboqs max=0
[round] 28/30 PASS
[AK-G] ek_pke vs liboqs max=0 mism_bytes=0
[AK-G] dk_pke vs liboqs max=0 mism_bytes=0
[PASS] AK-G ek/dk ≡ liboqs max=0
[round] 29/30 PASS
[AK-G] ek_pke vs liboqs max=0 mism_bytes=0
[AK-G] dk_pke vs liboqs max=0 mism_bytes=0
[PASS] AK-G ek/dk ≡ liboqs max=0
[round] 30/30 PASS
[SUCCESS] AK-G-pke-keygen (npu) rounds=30/30
source=op_statistic_20260914142502.csv
E2E_COMPUTE_US=782.560  # Σ Task Duration 主指标
E2E_SPAN_US=782.560
n_kernels=1
task_dur_us=782.560
task_span_us=782.560
k0=aiv_pke_keygen duration_us=782.560 wait_us=0.000

===== AK-K begin 2026-09-14T14:25:03+08:00 =====
- **AK-K** Alg.16 aiv: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=840.940 us (span=840.940, kernels=1)
[AK-K] dk_kem vs liboqs max=0 mism_bytes=0
[PASS] AK-K ek/dk ≡ liboqs max=0
[round] 28/30 PASS
[AK-K] ek_kem vs liboqs max=0 mism_bytes=0
[AK-K] dk_kem vs liboqs max=0 mism_bytes=0
[PASS] AK-K ek/dk ≡ liboqs max=0
[round] 29/30 PASS
[AK-K] ek_kem vs liboqs max=0 mism_bytes=0
[AK-K] dk_kem vs liboqs max=0 mism_bytes=0
[PASS] AK-K ek/dk ≡ liboqs max=0
[round] 30/30 PASS
[SUCCESS] AK-K-kem-keygen (npu) rounds=30/30
source=op_summary_20260914142640.csv
E2E_COMPUTE_US=840.940  # Σ Task Duration 主指标
E2E_SPAN_US=840.940
n_kernels=1
task_dur_us=840.940
task_span_us=840.940
k0=aiv_kem_keygen duration_us=840.940 wait_us=0.000

===== AE-E begin 2026-09-14T14:26:44+08:00 =====
- **AE-E** Alg.14 aiv: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=1198.180 us (span=1198.180, kernels=1)
[PASS] AE-E c ≡ liboqs max=0
[round] 27/30 PASS
[AE-E] c vs liboqs max=0 mism_bytes=0
[PASS] AE-E c ≡ liboqs max=0
[round] 28/30 PASS
[AE-E] c vs liboqs max=0 mism_bytes=0
[PASS] AE-E c ≡ liboqs max=0
[round] 29/30 PASS
[AE-E] c vs liboqs max=0 mism_bytes=0
[PASS] AE-E c ≡ liboqs max=0
[round] 30/30 PASS
[SUCCESS] AE-E-encrypt (npu) rounds=30/30
source=op_summary_20260914142823.csv
E2E_COMPUTE_US=1198.180  # Σ Task Duration 主指标
E2E_SPAN_US=1198.180
n_kernels=1
task_dur_us=1198.180
task_span_us=1198.180
k0=aiv_encrypt duration_us=1198.180 wait_us=0.000

===== AE-P begin 2026-09-14T14:28:26+08:00 =====
- **AE-P** Alg.17 aiv: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=1252.860 us (span=1252.860, kernels=1)
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 27/30 PASS
[AE-P] c vs liboqs max=0 mism_bytes=0
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 28/30 PASS
[AE-P] c vs liboqs max=0 mism_bytes=0
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 29/30 PASS
[AE-P] c vs liboqs max=0 mism_bytes=0
[AE-P] K vs liboqs max=0 (DEVICE_FO)
[round] 30/30 PASS
[SUCCESS] AE-P-encaps (npu) rounds=30/30
source=op_summary_20260914143003.csv
E2E_COMPUTE_US=1252.860  # Σ Task Duration 主指标
E2E_SPAN_US=1252.860
n_kernels=1
task_dur_us=1252.860
task_span_us=1252.860
k0=aiv_encaps duration_us=1252.860 wait_us=0.000

===== AD-D begin 2026-09-14T14:30:06+08:00 =====
- **AD-D** Alg.15 aiv: **PASS** rounds=30/30 hang=0 host_wall=90s ΣTaskDuration=320.340 us (span=320.340, kernels=1)
[PASS] AD-D m ≡ liboqs max=0
[round] 27/30 PASS
[AD-D] m vs liboqs max=0 mism_bytes=0
[PASS] AD-D m ≡ liboqs max=0
[round] 28/30 PASS
[AD-D] m vs liboqs max=0 mism_bytes=0
[PASS] AD-D m ≡ liboqs max=0
[round] 29/30 PASS
[AD-D] m vs liboqs max=0 mism_bytes=0
[PASS] AD-D m ≡ liboqs max=0
[round] 30/30 PASS
[SUCCESS] AD-D-decrypt (npu) rounds=30/30
source=op_summary_20260914143143.csv
E2E_COMPUTE_US=320.340  # Σ Task Duration 主指标
E2E_SPAN_US=320.340
n_kernels=1
task_dur_us=320.340
task_span_us=320.340
k0=aiv_decrypt duration_us=320.340 wait_us=0.000

===== AD-P begin 2026-09-14T14:31:46+08:00 =====
- **AD-P** Alg.18 aiv: **PASS** rounds=30/30 hang=0 host_wall=91s ΣTaskDuration=1626.320 us (span=1626.320, kernels=1)
[PASS] AD-P K ≡ liboqs max=0
[round] 27/30 PASS
[AD-P] K vs liboqs max=0 mism_bytes=0
[PASS] AD-P K ≡ liboqs max=0
[round] 28/30 PASS
[AD-P] K vs liboqs max=0 mism_bytes=0
[PASS] AD-P K ≡ liboqs max=0
[round] 29/30 PASS
[AD-P] K vs liboqs max=0 mism_bytes=0
[PASS] AD-P K ≡ liboqs max=0
[round] 30/30 PASS
[SUCCESS] AD-P-decaps (npu) rounds=30/30
source=op_statistic_20260914143326.csv
E2E_COMPUTE_US=1626.320  # Σ Task Duration 主指标
E2E_SPAN_US=1626.320
n_kernels=1
task_dur_us=1626.320
task_span_us=1626.320
k0=aiv_decaps duration_us=1626.320 wait_us=0.000


## Totals
pass=12 fail=0 hang=0 rounds=30

```
id	alg	route	status	hang	pass_rounds	rounds	host_wall_s	task_dur_us	task_span_us	n_kernels	log
KG16	13	cann	PASS	0	30	30	91	579.480	579.480	1	/mnt/workspace/ops12_npu30_20260914T061321Z/KG16.log
KK07	16	cann	PASS	0	30	30	91	683.480	683.480	1	/mnt/workspace/ops12_npu30_20260914T061321Z/KK07.log
EN16	14	cann	PASS	0	30	30	91	577.320	577.320	1	/mnt/workspace/ops12_npu30_20260914T061321Z/EN16.log
EP07	17	cann	PASS	0	30	30	92	605.540	605.540	1	/mnt/workspace/ops12_npu30_20260914T061321Z/EP07.log
DN16	15	cann	PASS	0	30	30	86	455.100	455.100	1	/mnt/workspace/ops12_npu30_20260914T061321Z/DN16.log
DP07	18	cann	PASS	0	30	30	91	1095.380	1095.380	1	/mnt/workspace/ops12_npu30_20260914T061321Z/DP07.log
AK-G	13	aiv	PASS	0	30	30	91	782.560	782.560	1	/mnt/workspace/ops12_npu30_20260914T061321Z/AK-G.log
AK-K	16	aiv	PASS	0	30	30	91	840.940	840.940	1	/mnt/workspace/ops12_npu30_20260914T061321Z/AK-K.log
AE-E	14	aiv	PASS	0	30	30	91	1198.180	1198.180	1	/mnt/workspace/ops12_npu30_20260914T061321Z/AE-E.log
AE-P	17	aiv	PASS	0	30	30	91	1252.860	1252.860	1	/mnt/workspace/ops12_npu30_20260914T061321Z/AE-P.log
AD-D	15	aiv	PASS	0	30	30	90	320.340	320.340	1	/mnt/workspace/ops12_npu30_20260914T061321Z/AD-D.log
AD-P	18	aiv	PASS	0	30	30	91	1626.320	1626.320	1	/mnt/workspace/ops12_npu30_20260914T061321Z/AD-P.log
```
