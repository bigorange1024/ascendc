# stable Ops12 NPU ×10 + Σ Task Duration
- stamp: stable_ops12_npu10_20260917T073525Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- policy: **build once** then SKIP_BUILD; correctness RUN_ROUNDS≤10; **no roundtrip this driver**（先正确性+Task Duration）
- perf: 每算子 1× lean msprof；主指标 e2e_compute_us = Σ Task Duration
- git: 766ea37 cursor/kem-2launch-sticky-1534

===== kg-cube begin 2026-09-17T15:35:29+08:00 =====
- **kg-cube** Alg.13 cube: **PASS** rounds=10/10 hang=0 host_wall=81s ΣTaskDuration=578.980 us (span=578.980, kernels=1)
[round] 2/9 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 3/9 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 4/9 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 5/9 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 6/9 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 7/9 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 8/9 PASS
[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle=liboqs_pke_ref:/mnt/workspace/ascendc/scripts/liboqs_pke_ref host_launch=1
[round] 9/9 PASS
[SUCCESS] KG16-pke-keygen-1launch (npu) rounds=9/9 exit=0 + ek/dk≡liboqs max=0 + host_launch=1
source=op_summary_20260917153700.csv
E2E_COMPUTE_US=578.980  # Σ Task Duration 主指标
E2E_SPAN_US=578.980
n_kernels=1
task_dur_us=578.980
task_span_us=578.980
k0=kg_fused_1 duration_us=578.980 wait_us=0.000

===== enc-cube begin 2026-09-17T15:37:00+08:00 =====
- **enc-cube** Alg.14 cube: **PASS** rounds=10/10 hang=0 host_wall=85s ΣTaskDuration=574.600 us (span=574.600, kernels=1)
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[round] 5/9 PASS
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[round] 6/9 PASS
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[round] 7/9 PASS
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[round] 8/9 PASS
[liboqs_vs_asc] PASS c.bin max=0 (1568 bytes)
[c] HARD PASS max=0
[round] 9/9 PASS
[SUCCESS] EN16-encrypt-1launch (npu) rounds=9/9 exit=0 + c≡liboqs max=0 + host_launch=1
source=op_summary_20260917153836.csv
E2E_COMPUTE_US=574.600  # Σ Task Duration 主指标
E2E_SPAN_US=574.600
n_kernels=1
task_dur_us=574.600
task_span_us=574.600
k0=enc_fused_1 duration_us=574.600 wait_us=0.000

===== dec-cube begin 2026-09-17T15:38:36+08:00 =====
- **dec-cube** Alg.15 cube: **PASS** rounds=10/10 hang=0 host_wall=44s ΣTaskDuration=454.360 us (span=454.360, kernels=1)
[round] 2/9 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 3/9 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 4/9 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 5/9 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 6/9 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 7/9 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 8/9 PASS
[SUCCESS] DN16 PASS_SYNC + PASS_IO oracle=liboqs
[round] 9/9 PASS
[SUCCESS] DN16-decrypt-1launch (npu) rounds=9/9
source=op_summary_20260917153927.csv
E2E_COMPUTE_US=454.360  # Σ Task Duration 主指标
E2E_SPAN_US=454.360
n_kernels=1
task_dur_us=454.360
task_span_us=454.360
k0=dn16_decrypt_fused_custom duration_us=454.360 wait_us=0.000

===== kk-cube begin 2026-09-17T15:39:30+08:00 =====
