# ML-DSA Cube 满核 · lean Σ Task Duration
- stamp: mldsa_cube_fullchip_20261007T142902Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- PS_LIST=44 65 87 OPS=keygen sign verify
- NS_CUBE=1 20 FULLCHIP_N=20
- 语义：N=1 → blockDim=16 BAT 并行；N>1 → blockDim=N 每 AIC 串行 BAT
- 口径：ΣTD µs；ops/s=N/(ΣTD×1e-6)；η=T1/TN；**禁 host wall**
- 树：ascendc-tests/probe-f204-cube-{op}-device-{ps}
- msprof=/usr/local/Ascend/cann-9.1.0/bin/msprof

| ps | op | N | status | ΣTD (µs) | η | ops/s |
|----|----|---|--------|---------:|--:|------:|
| 44 | keygen | 1 | PASS | 880.198 | 1.0000 | 1136 |
| 44 | sign | 1 | PASS | 2860.757 | 1.0000 | 350 |
| 44 | verify | 1 | PASS | 830.376 | 1.0000 | 1204 |
| 65 | keygen | 1 | PASS | 1437.048 | 1.0000 | 696 |
| 65 | sign | 1 | PASS | 1634.293 | 1.0000 | 612 |
| 65 | verify | 1 | PASS | 1205.964 | 1.0000 | 829 |
| 87 | keygen | 1 | PASS | 2228.524 | 1.0000 | 449 |
| 87 | sign | 1 | PASS | 2335.006 | 1.0000 | 428 |
| 87 | verify | 1 | PASS | 1456.329 | 1.0000 | 687 |
| 44 | keygen | 20 | PASS | 947.519 | 0.9290 | 21108 |
| 44 | sign | 20 | PASS | 3503.330 | 0.8166 | 5709 |
| 44 | verify | 20 | PASS | 913.438 | 0.9091 | 21895 |
| 65 | keygen | 20 | PASS | 1507.470 | 0.9533 | 13267 |
| 65 | sign | 20 | PASS | 1862.977 | 0.8772 | 10736 |
| 65 | verify | 20 | PASS | 1296.586 | 0.9301 | 15425 |
| 87 | keygen | 20 | PASS | 2297.306 | 0.9701 | 8706 |
| 87 | sign | 20 | PASS | 2598.592 | 0.8986 | 7696 |
| 87 | verify | 20 | PASS | 1552.311 | 0.9382 | 12884 |

## results.tsv
```
ps	op	N	status	task_dur_us	eta_vs_N1	ops_per_s	log
44	keygen	1	PASS	880.198	1.0000	1136	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_44_keygen_mi1.log
44	sign	1	PASS	2860.757	1.0000	350	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_44_sign_mi1.log
44	verify	1	PASS	830.376	1.0000	1204	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_44_verify_mi1.log
65	keygen	1	PASS	1437.048	1.0000	696	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_65_keygen_mi1.log
65	sign	1	PASS	1634.293	1.0000	612	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_65_sign_mi1.log
65	verify	1	PASS	1205.964	1.0000	829	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_65_verify_mi1.log
87	keygen	1	PASS	2228.524	1.0000	449	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_87_keygen_mi1.log
87	sign	1	PASS	2335.006	1.0000	428	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_87_sign_mi1.log
87	verify	1	PASS	1456.329	1.0000	687	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_87_verify_mi1.log
44	keygen	20	PASS	947.519	0.9290	21108	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_44_keygen_mi20.log
44	sign	20	PASS	3503.330	0.8166	5709	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_44_sign_mi20.log
44	verify	20	PASS	913.438	0.9091	21895	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_44_verify_mi20.log
65	keygen	20	PASS	1507.470	0.9533	13267	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_65_keygen_mi20.log
65	sign	20	PASS	1862.977	0.8772	10736	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_65_sign_mi20.log
65	verify	20	PASS	1296.586	0.9301	15425	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_65_verify_mi20.log
87	keygen	20	PASS	2297.306	0.9701	8706	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_87_keygen_mi20.log
87	sign	20	PASS	2598.592	0.8986	7696	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_87_sign_mi20.log
87	verify	20	PASS	1552.311	0.9382	12884	/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z/cube_87_verify_mi20.log
```

MLDSA_CUBE_FULLCHIP_DONE pass=18 fail=0 2026-10-07T15:31:07+00:00
OUT=/workspace/user_data/mldsa_cube_fullchip_20261007T142902Z

> 契约：N=1 为 bat16 单例；N=20 为每 AIC 串行 BAT 真 MULTI_INST（与 KEM cube 同构）。
