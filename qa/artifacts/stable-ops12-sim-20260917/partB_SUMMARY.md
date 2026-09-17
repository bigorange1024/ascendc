# stable Ops12 Part B KEM roundtrip SIM (2026-09-17)

- gate: liboqs random fixture → AscendC KeyGen+Encaps+Decaps(+reject) same inputs
- SKIP_CPU=1 SIM_TRIALS=1 SKIP_BUILD=1
- cube-ntt: **===== PartB cube-ntt 05:07:01 =====
[FAIL] partB cube-ntt rc=1
[INFO] AicWrapper attach AIC 19, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 20, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 21, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 22, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 23, num_vec_core=2, num_subcore=3
[INFO] Chip 0 AIC / Scheduler / Soc periods: 200.0000 / 200.0000 / 105.0000
[INFO] chip 0 die 0 device created
================================================================================
>>>>                                                                        
>>>>                             " PEM MODEL "                                
>>>>             Total no. of 1 chip(s) Model Init Success!                
>>>>                                                                        
================================================================================
[INFO] Model Start Time: 2026-09-17 05:07:17
[DRVSTUB_LOG] driver_api.c:556 sendSwapBuf:swapbuf_base_addr:10000000
[DRVSTUB_LOG] driver_api.c:557 sendSwapBuf:sq:0 swapbuf_addr:10000000
[DRVSTUB_LOG] driver_api.c:556 sendSwapBuf:swapbuf_base_addr:10000000
[DRVSTUB_LOG] driver_api.c:557 sendSwapBuf:sq:1 swapbuf_addr:10000040
[DRVSTUB_LOG] driver_api.c:556 sendSwapBuf:swapbuf_base_addr:10000000
[DRVSTUB_LOG] driver_api.c:557 sendSwapBuf:sq:2 swapbuf_addr:10000080
[DRVSTUB_LOG] driver_api.c:556 sendSwapBuf:swapbuf_base_addr:10000000
[DRVSTUB_LOG] driver_api.c:557 sendSwapBuf:sq:3 swapbuf_addr:100000c0
[KK07] SIM fused kk_fused_1 begin (expect 1 launch; Alg.16)
[KK07] SIM fused done (device Alg.16; no Host mid-sync)
[INFO] Model Stop Time: 2026-09-17 05:11:10
Model RUN TIME: 232714 ms
[INFO] Total tick: 1207454
[INFO] Model stopped successfully.
[KK07] host_launch_count=1 (expect 1)
[KK07] segments finished OK (Alg.16 KeyGen_internal 1-launch)
[wall_sec] 233.303
[kernel-run-timeout] wall_sec=233.303 budget=1800s rc=0 bin=ascendc_kernels_bbit
[camodel_sim_log] purged 290 heavy dump file(s) under /workspace/examples/stable/ml-kem/ml-kem-1024/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k4/sim_log (KEEP_SIM_DUMPS=1 to retain)
[OK] ek_kem max_abs=0 n=1568
[OK] dk_kem max_abs=0 n=3168
[SUCCESS] KK07 ek_kem/dk_kem ≡ liboqs max=0 oracle=liboqs_kem_ref:/workspace/scripts/liboqs_kem_ref host_launch=1 alg=16
[round] 1/1 PASS
[SUCCESS] KK07-kem-keygen-1launch (sim) rounds=1/1 exit=0 + ek/dk_kem≡liboqs max=0 + host_launch=1
[liboqs_kem_vs] FAIL ek_kem max=242 (got 1568B vs ref 1568B)
[liboqs_kem_vs] FAIL dk_kem max=247 (got 3168B vs ref 3168B)
FAIL**
- aiv-ntt: **===== PartB aiv-ntt 05:11:14 =====
[FAIL] partB aiv-ntt rc=1
[INFO] AicWrapper attach AIC 15, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 16, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 17, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 18, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 19, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 20, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 21, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 22, num_vec_core=2, num_subcore=3
[INFO] AicWrapper attach AIC 23, num_vec_core=2, num_subcore=3
[INFO] Chip 0 AIC / Scheduler / Soc periods: 200.0000 / 200.0000 / 105.0000
[INFO] chip 0 die 0 device created
================================================================================
>>>>                                                                        
>>>>                             " PEM MODEL "                                
>>>>             Total no. of 1 chip(s) Model Init Success!                
>>>>                                                                        
================================================================================
[INFO] Model Start Time: 2026-09-17 05:11:30
[DRVSTUB_LOG] driver_api.c:556 sendSwapBuf:swapbuf_base_addr:10000000
[DRVSTUB_LOG] driver_api.c:557 sendSwapBuf:sq:0 swapbuf_addr:10000000
[DRVSTUB_LOG] driver_api.c:556 sendSwapBuf:swapbuf_base_addr:10000000
[DRVSTUB_LOG] driver_api.c:557 sendSwapBuf:sq:1 swapbuf_addr:10000040
[DRVSTUB_LOG] driver_api.c:556 sendSwapBuf:swapbuf_base_addr:10000000
[DRVSTUB_LOG] driver_api.c:557 sendSwapBuf:sq:2 swapbuf_addr:10000080
[DRVSTUB_LOG] driver_api.c:556 sendSwapBuf:swapbuf_base_addr:10000000
[DRVSTUB_LOG] driver_api.c:557 sendSwapBuf:sq:3 swapbuf_addr:100000c0
[INFO] Model Stop Time: 2026-09-17 05:15:38
Model RUN TIME: 247210 ms
[INFO] Total tick: 1358205
[INFO] Model stopped successfully.
[wall_sec] 248.538
[kernel-run-timeout] wall_sec=248.538 budget=600s rc=0 bin=ascendc_kernels_bbit
[camodel_sim_log] purged 291 heavy dump file(s) under /workspace/examples/stable/ml-kem/ml-kem-1024/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k4/sim_log (KEEP_SIM_DUMPS=1 to retain)
[AK-K] ek_kem vs liboqs max=0 mism_bytes=0
[AK-K] dk_kem vs liboqs max=0 mism_bytes=0
[PASS] AK-K ek/dk ≡ liboqs max=0
[round] 1/1 PASS
[SUCCESS] AK-K-kem-keygen (sim) rounds=1/1
[liboqs_kem_vs] FAIL ek_kem max=245 (got 1568B vs ref 1568B)
[liboqs_kem_vs] FAIL dk_kem max=251 (got 3168B vs ref 3168B)
FAIL**

Logs: `/opt/cursor/artifacts/stable-ops12-sim-20260917/partB-cube-ntt.log` · `/opt/cursor/artifacts/stable-ops12-sim-20260917/partB-aiv-ntt.log`
