# F203/F204 T_io remasure 20261026T044130Z
- tip: 2a466984 (ep-cube merged)
- ASCEND_DEVICE_ID=0
- phase1 ops12_1024 rc=0
- phase2 ops12_512_768 rc=0
- phase3 mldsa_aiv rc=0
- phase4 mldsa_cube rc=0
- fail=0 (after ep-cube retry → 72/72 PASS)
- ep-cube T_io: 512=927 768=1019 1024=1217 µs

## ops12_1024_copy/results.tsv
```
id	alg	route	status	hang	pass_rounds	rounds	host_wall_s	tio_us	launches	task_dur_us	task_span_us	n_kernels	log
kg-cube	13	cube	PASS	0	3	3	52	1195	1	584.500	584.500	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/kg-cube.log
enc-cube	14	cube	PASS	0	3	3	67	1148	1	569.220	569.220	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/enc-cube.log
dec-cube	15	cube	PASS	0	3	3	24	1021	1	455.440	455.440	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/dec-cube.log
kk-cube	16	cube	PASS	0	3	3	64	1268	1	684.760	684.760	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/kk-cube.log
ep-cube	17	cube	FAIL	0	0	3	57	NA	NA	NA	NA	0	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/ep-cube.log
dp-cube	18	cube	PASS	0	3	3	117	1741	1	1084.480	1084.480	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/dp-cube.log
kg-aiv	13	aiv	PASS	0	3	3	30	1370	1	778.320	778.320	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/kg-aiv.log
enc-aiv	14	aiv	PASS	0	3	3	33	1781	1	1204.940	1204.940	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/enc-aiv.log
dec-aiv	15	aiv	PASS	0	3	3	28	887	1	320.680	320.680	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/dec-aiv.log
kk-aiv	16	aiv	PASS	0	3	3	31	1411	1	841.760	841.760	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/kk-aiv.log
ep-aiv	17	aiv	PASS	0	3	3	35	1782	1	1240.800	1240.800	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/ep-aiv.log
dp-aiv	18	aiv	PASS	0	3	3	42	2165	1	1612.200	1612.200	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_1024/dp-aiv.log
```

## ops12_512_768_copy/results.tsv
```
id	alg	route	status	hang	pass_rounds	rounds	host_wall_s	tio_us	launches	task_dur_us	task_span_us	n_kernels	log
512-kg-cube	13	cube	PASS	0	3	3	50	829	1	206.920	206.920	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-kg-cube.log
512-enc-cube	14	cube	PASS	0	3	3	65	868	1	255.580	255.580	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-enc-cube.log
512-dec-cube	15	cube	PASS	0	3	3	25	836	1	258.840	258.840	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-dec-cube.log
512-kk-cube	16	cube	PASS	0	3	3	64	870	1	261.000	261.000	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-kk-cube.log
512-ep-cube	17	cube	FAIL	0	0	3	57	NA	NA	NA	NA	0	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-ep-cube.log
512-dp-cube	18	cube	PASS	0	3	3	112	1181	1	544.760	544.760	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-dp-cube.log
512-kg-aiv	13	aiv	PASS	0	3	3	30	806	1	247.680	247.680	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-kg-aiv.log
512-enc-aiv	14	aiv	PASS	0	3	3	33	1031	1	482.500	482.500	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-enc-aiv.log
512-dec-aiv	15	aiv	PASS	0	3	3	27	763	1	195.780	195.780	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-dec-aiv.log
512-kk-aiv	16	aiv	PASS	0	3	3	31	848	1	274.220	274.220	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-kk-aiv.log
512-ep-aiv	17	aiv	PASS	0	3	3	35	1034	1	497.920	497.920	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-ep-aiv.log
512-dp-aiv	18	aiv	PASS	0	3	3	41	1278	1	719.820	719.820	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/512-dp-aiv.log
768-kg-cube	13	cube	PASS	0	3	3	51	927	1	359.080	359.080	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-kg-cube.log
768-enc-cube	14	cube	PASS	0	3	3	67	988	1	391.920	391.920	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-enc-cube.log
768-dec-cube	15	cube	PASS	0	3	3	25	916	1	354.300	354.300	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-dec-cube.log
768-kk-cube	16	cube	PASS	0	3	3	67	1055	1	438.020	438.020	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-kk-cube.log
768-ep-cube	17	cube	FAIL	0	0	3	59	NA	NA	NA	NA	0	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-ep-cube.log
768-dp-cube	18	cube	PASS	0	3	3	115	1455	1	784.540	784.540	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-dp-cube.log
768-kg-aiv	13	aiv	PASS	0	3	3	30	1055	1	463.860	463.860	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-kg-aiv.log
768-enc-aiv	14	aiv	PASS	0	3	3	34	1353	1	791.680	791.680	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-enc-aiv.log
768-dec-aiv	15	aiv	PASS	0	3	3	30	791	1	251.880	251.880	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-dec-aiv.log
768-kk-aiv	16	aiv	PASS	0	3	3	33	1062	1	502.280	502.280	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-kk-aiv.log
768-ep-aiv	17	aiv	PASS	0	3	3	35	1392	1	821.860	821.860	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-ep-aiv.log
768-dp-aiv	18	aiv	PASS	0	3	3	41	1628	1	1111.940	1111.940	1	/mnt/workspace/f203204_tio_20261026T044130Z/ops12_512_768/768-dp-aiv.log
```

## mldsa_aiv/results.tsv
```
tree	ps	op	N	status	tio_us	launches	task_dur_us	eta_vs_N1	ops_per_s	log
stable	44	keygen	1	PASS	1286	1	776.980	1.0000	778	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_44_keygen_mi1.log
stable	44	sign	1	PASS	3730	1	3198.840	1.0000	268	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_44_sign_mi1.log
stable	44	verify	1	PASS	1562	1	974.880	1.0000	640	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_44_verify_mi1.log
stable	65	keygen	1	PASS	1887	1	1334.760	1.0000	530	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_65_keygen_mi1.log
stable	65	sign	1	PASS	2605	1	2078.760	1.0000	384	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_65_sign_mi1.log
stable	65	verify	1	PASS	2128	1	1579.180	1.0000	470	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_65_verify_mi1.log
stable	87	keygen	1	PASS	2770	1	2177.640	1.0000	361	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_87_keygen_mi1.log
stable	87	sign	1	PASS	3641	1	3096.300	1.0000	275	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_87_sign_mi1.log
stable	87	verify	1	PASS	2909	1	2382.640	1.0000	344	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_87_verify_mi1.log
stable	44	keygen	40	PASS	1363	1	784.720	0.9435	29347	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_44_keygen_mi40.log
stable	44	sign	40	PASS	3756	1	3213.140	0.9931	10650	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_44_sign_mi40.log
stable	44	verify	40	PASS	1568	1	982.260	0.9962	25510	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_44_verify_mi40.log
stable	65	keygen	40	PASS	1913	1	1344.800	0.9864	20910	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_65_keygen_mi40.log
stable	65	sign	40	PASS	2663	1	2092.660	0.9782	15021	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_65_sign_mi40.log
stable	65	verify	40	PASS	2185	1	1591.420	0.9739	18307	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_65_verify_mi40.log
stable	87	keygen	40	PASS	2719	1	2192.600	1.0188	14711	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_87_keygen_mi40.log
stable	87	sign	40	PASS	3662	1	3115.060	0.9943	10923	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_87_sign_mi40.log
stable	87	verify	40	PASS	2976	1	2389.140	0.9775	13441	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_aiv/stable_87_verify_mi40.log
```

## mldsa_cube/results.tsv
```
ps	op	N	status	tio_us	launches	task_dur_us	eta_vs_N1	ops_per_s	log
44	keygen	1	PASS	1533	1	874.280	1.0000	652	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_44_keygen_mi1.log
44	sign	1	PASS	3536	1	2841.520	1.0000	283	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_44_sign_mi1.log
44	verify	1	PASS	1489	1	823.400	1.0000	672	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_44_verify_mi1.log
65	keygen	1	PASS	2139	1	1438.640	1.0000	468	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_65_keygen_mi1.log
65	sign	1	PASS	2309	1	1632.880	1.0000	433	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_65_sign_mi1.log
65	verify	1	PASS	1866	1	1204.380	1.0000	536	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_65_verify_mi1.log
87	keygen	1	PASS	2926	1	2226.460	1.0000	342	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_87_keygen_mi1.log
87	sign	1	PASS	3011	1	2350.380	1.0000	332	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_87_sign_mi1.log
87	verify	1	PASS	2085	1	1459.980	1.0000	480	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_87_verify_mi1.log
44	keygen	20	PASS	1754	1	944.080	0.8740	11403	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_44_keygen_mi20.log
44	sign	20	PASS	4261	1	3510.900	0.8299	4694	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_44_sign_mi20.log
44	verify	20	PASS	1615	1	906.960	0.9220	12384	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_44_verify_mi20.log
65	keygen	20	PASS	2329	1	1498.680	0.9184	8587	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_65_keygen_mi20.log
65	sign	20	PASS	2670	1	1855.440	0.8648	7491	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_65_sign_mi20.log
65	verify	20	PASS	1962	1	1296.760	0.9511	10194	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_65_verify_mi20.log
87	keygen	20	PASS	3069	1	2294.560	0.9534	6517	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_87_keygen_mi20.log
87	sign	20	PASS	3304	1	2593.080	0.9113	6053	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_87_sign_mi20.log
87	verify	20	PASS	2280	1	1552.840	0.9145	8772	/mnt/workspace/f203204_tio_20261026T044130Z/mldsa_cube/stable_cube_87_verify_mi20.log
```

