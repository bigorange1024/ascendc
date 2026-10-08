# ML-DSA stable Cube · 单核+满核 lean Σ Task Duration
- stamp: mldsa_stable_cube_fullchip_20261008T005836Z
- SOC=Ascend910B3 ASCEND_DEVICE_ID=0
- 树：examples/stable/.../cube-ntt/stable-fips204-mldsa-{op}-cube-ntt-{ps}
- NS_CUBE=1 20 FULLCHIP_N=20
- N=1 bat16；N>1 serial-bat-per-aic；ops/s=N/(ΣTD×1e-6)；禁 host wall
- MLDSA_STABLE_CUBE_FULLCHIP_DONE pass=18 fail=0 2026-10-08T02:13:28+00:00

| ps | op | N | status | ΣTD (µs) | η | ops/s |
|----|----|---|--------|---------:|--:|------:|
| 44 | keygen | 1 | PASS | 877.220 | 1.0000 | 1140 |
| 44 | sign | 1 | PASS | 2855.440 | 1.0000 | 350 |
| 44 | verify | 1 | PASS | 834.120 | 1.0000 | 1199 |
| 65 | keygen | 1 | PASS | 1430.040 | 1.0000 | 699 |
| 65 | sign | 1 | PASS | 1650.660 | 1.0000 | 606 |
| 65 | verify | 1 | PASS | 1207.720 | 1.0000 | 828 |
| 87 | keygen | 1 | PASS | 2226.940 | 1.0000 | 449 |
| 87 | sign | 1 | PASS | 2319.120 | 1.0000 | 431 |
| 87 | verify | 1 | PASS | 1438.420 | 1.0000 | 695 |
| 44 | keygen | 20 | PASS | 944.180 | 0.9291 | 21182 |
| 44 | sign | 20 | PASS | 3447.380 | 0.8283 | 5802 |
| 44 | verify | 20 | PASS | 909.540 | 0.9171 | 21989 |
| 65 | keygen | 20 | PASS | 1502.600 | 0.9517 | 13310 |
| 65 | sign | 20 | PASS | 1861.120 | 0.8869 | 10746 |
| 65 | verify | 20 | PASS | 1297.000 | 0.9312 | 15420 |
| 87 | keygen | 20 | PASS | 2293.620 | 0.9709 | 8720 |
| 87 | sign | 20 | PASS | 2602.120 | 0.8912 | 7686 |
| 87 | verify | 20 | PASS | 1552.360 | 0.9266 | 12884 |
