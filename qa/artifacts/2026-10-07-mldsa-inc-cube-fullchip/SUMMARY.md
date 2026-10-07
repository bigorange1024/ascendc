# ML-DSA incubating Cube · 单核+满核 lean Σ Task Duration
- stamp: mldsa_inc_cube_fullchip_20261007T161352Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- 树：examples/incubating/.../cube-ntt/exp-fips204-mldsa-{op}-cube-ntt-{ps}
- NS_CUBE=1 20 FULLCHIP_N=20
- N=1 bat16；N>1 serial-bat-per-aic；ops/s=N/(ΣTD×1e-6)；禁 host wall

| ps | op | N | status | ΣTD (µs) | η | ops/s |
|----|----|---|--------|---------:|--:|------:|
| 44 | keygen | 1 | PASS | 888.178 | 1.0000 | 1126 |
| 44 | sign | 1 | PASS | 2787.835 | 1.0000 | 359 |
| 44 | verify | 1 | PASS | 833.977 | 1.0000 | 1199 |
| 65 | keygen | 1 | PASS | 1432.288 | 1.0000 | 698 |
| 65 | sign | 1 | PASS | 1615.492 | 1.0000 | 619 |
| 65 | verify | 1 | PASS | 1224.185 | 1.0000 | 817 |
| 87 | keygen | 1 | PASS | 2222.384 | 1.0000 | 450 |
| 87 | sign | 1 | PASS | 2332.947 | 1.0000 | 429 |
| 87 | verify | 1 | PASS | 1448.169 | 1.0000 | 691 |
| 44 | keygen | 20 | PASS | 952.859 | 0.9321 | 20989 |
| 44 | sign | 20 | PASS | 3451.809 | 0.8076 | 5794 |
| 44 | verify | 20 | PASS | 918.118 | 0.9084 | 21784 |
| 65 | keygen | 20 | PASS | 1504.090 | 0.9523 | 13297 |
| 65 | sign | 20 | PASS | 1871.097 | 0.8634 | 10689 |
| 65 | verify | 20 | PASS | 1300.066 | 0.9416 | 15384 |
| 87 | keygen | 20 | PASS | 2296.406 | 0.9678 | 8709 |
| 87 | sign | 20 | PASS | 2617.632 | 0.8912 | 7640 |
| 87 | verify | 20 | PASS | 1556.272 | 0.9305 | 12851 |

## results.tsv
```
ps	op	N	status	task_dur_us	eta_vs_N1	ops_per_s	log
44	keygen	1	PASS	888.178	1.0000	1126	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_44_keygen_mi1.log
44	sign	1	PASS	2787.835	1.0000	359	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_44_sign_mi1.log
44	verify	1	PASS	833.977	1.0000	1199	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_44_verify_mi1.log
65	keygen	1	PASS	1432.288	1.0000	698	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_65_keygen_mi1.log
65	sign	1	PASS	1615.492	1.0000	619	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_65_sign_mi1.log
65	verify	1	PASS	1224.185	1.0000	817	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_65_verify_mi1.log
87	keygen	1	PASS	2222.384	1.0000	450	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_87_keygen_mi1.log
87	sign	1	PASS	2332.947	1.0000	429	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_87_sign_mi1.log
87	verify	1	PASS	1448.169	1.0000	691	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_87_verify_mi1.log
44	keygen	20	PASS	952.859	0.9321	20989	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_44_keygen_mi20.log
44	sign	20	PASS	3451.809	0.8076	5794	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_44_sign_mi20.log
44	verify	20	PASS	918.118	0.9084	21784	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_44_verify_mi20.log
65	keygen	20	PASS	1504.090	0.9523	13297	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_65_keygen_mi20.log
65	sign	20	PASS	1871.097	0.8634	10689	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_65_sign_mi20.log
65	verify	20	PASS	1300.066	0.9416	15384	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_65_verify_mi20.log
87	keygen	20	PASS	2296.406	0.9678	8709	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_87_keygen_mi20.log
87	sign	20	PASS	2617.632	0.8912	7640	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_87_sign_mi20.log
87	verify	20	PASS	1556.272	0.9305	12851	/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z/inc_cube_87_verify_mi20.log
```

MLDSA_INC_CUBE_FULLCHIP_DONE pass=18 fail=0 2026-10-07T17:15:23+00:00
OUT=/workspace/user_data/mldsa_inc_cube_fullchip_20261007T161352Z
