# ML-DSA NPU lean Σ Task Duration
- stamp: mldsa_npu_lean_20261007T112111Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- 口径：Σ Task Duration（µs）；吞吐 = 1e6/ΣTD（单实例）；**禁 host wall**
- msprof=/usr/local/Ascend/cann-9.1.0/bin/msprof

| tag | op | ps | route | status | ΣTD (µs) | ops/s |
|-----|----|----|-------|--------|---------:|------:|
| KeyGen_44_aiv | KeyGen | 44 | aiv | PASS | 759.495 | 1317 |
| KeyGen_65_aiv | KeyGen | 65 | aiv | PASS | 1307.686 | 765 |
| KeyGen_87_aiv | KeyGen | 87 | aiv | PASS | 2137.483 | 468 |
| Sign_44_aiv | Sign | 44 | aiv | PASS | 3230.084 | 310 |
| Sign_65_aiv | Sign | 65 | aiv | PASS | 2114.443 | 473 |
| Sign_87_aiv | Sign | 87 | aiv | PASS | 3132.823 | 319 |
| Verify_44_aiv | Verify | 44 | aiv | PASS | 1004.400 | 996 |
| Verify_65_aiv | Verify | 65 | aiv | PASS | 1592.092 | 628 |
| Verify_87_aiv | Verify | 87 | aiv | PASS | 2409.908 | 415 |
| KeyGen_44_cube | KeyGen | 44 | cube | PASS | 851.117 | 1175 |
| KeyGen_65_cube | KeyGen | 65 | cube | PASS | 1407.348 | 711 |
| KeyGen_87_cube | KeyGen | 87 | cube | PASS | 2213.845 | 452 |
| Sign_44_cube | Sign | 44 | cube | PASS | 2830.177 | 353 |
| Sign_65_cube | Sign | 65 | cube | PASS | 1664.414 | 601 |
| Sign_87_cube | Sign | 87 | cube | PASS | 2342.467 | 427 |
| Verify_44_cube | Verify | 44 | cube | PASS | 838.937 | 1192 |
| Verify_65_cube | Verify | 65 | cube | PASS | 1205.944 | 829 |
| Verify_87_cube | Verify | 87 | cube | PASS | 1463.109 | 683 |

## results.tsv
```
tag	op	ps	route	status	task_dur_us	ops_per_s	log
KeyGen_44_aiv	KeyGen	44	aiv	PASS	759.495	1317	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/KeyGen_44_aiv.log
KeyGen_65_aiv	KeyGen	65	aiv	PASS	1307.686	765	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/KeyGen_65_aiv.log
KeyGen_87_aiv	KeyGen	87	aiv	PASS	2137.483	468	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/KeyGen_87_aiv.log
Sign_44_aiv	Sign	44	aiv	PASS	3230.084	310	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Sign_44_aiv.log
Sign_65_aiv	Sign	65	aiv	PASS	2114.443	473	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Sign_65_aiv.log
Sign_87_aiv	Sign	87	aiv	PASS	3132.823	319	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Sign_87_aiv.log
Verify_44_aiv	Verify	44	aiv	PASS	1004.400	996	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Verify_44_aiv.log
Verify_65_aiv	Verify	65	aiv	PASS	1592.092	628	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Verify_65_aiv.log
Verify_87_aiv	Verify	87	aiv	PASS	2409.908	415	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Verify_87_aiv.log
KeyGen_44_cube	KeyGen	44	cube	PASS	851.117	1175	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/KeyGen_44_cube.log
KeyGen_65_cube	KeyGen	65	cube	PASS	1407.348	711	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/KeyGen_65_cube.log
KeyGen_87_cube	KeyGen	87	cube	PASS	2213.845	452	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/KeyGen_87_cube.log
Sign_44_cube	Sign	44	cube	PASS	2830.177	353	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Sign_44_cube.log
Sign_65_cube	Sign	65	cube	PASS	1664.414	601	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Sign_65_cube.log
Sign_87_cube	Sign	87	cube	PASS	2342.467	427	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Sign_87_cube.log
Verify_44_cube	Verify	44	cube	PASS	838.937	1192	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Verify_44_cube.log
Verify_65_cube	Verify	65	cube	PASS	1205.944	829	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Verify_65_cube.log
Verify_87_cube	Verify	87	cube	PASS	1463.109	683	/workspace/user_data/mldsa_npu_lean_20261007T112111Z/Verify_87_cube.log
```

MLDSA_LEAN_DONE pass=18 fail=0 2026-10-07T11:47:05+00:00
OUT=/workspace/user_data/mldsa_npu_lean_20261007T112111Z
