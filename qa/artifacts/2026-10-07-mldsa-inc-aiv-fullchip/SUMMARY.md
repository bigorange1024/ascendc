# ML-DSA incubating AIV · 单核+满核 lean Σ Task Duration
- stamp: mldsa_aiv_fullchip_20261007T174439Z (+ sign87 N=1 fix 20261007T180650Z)
- SOC=Ascend910B3 TREE=incubating NS_AIV=1 40
- Sign PackSig 本地+CopyWordsToGm 已回灌 incubating；87 Sign Host 对齐无 nIters kernel ABI
- MLDSA_INC_AIV_FULLCHIP_DONE pass=18 fail=0

| ps | op | N | status | ΣTD (µs) | η | ops/s |
|----|----|---|--------|---------:|--:|------:|
| 44 | keygen | 1 | PASS | 777.696 | 1.0000 | 1286 |
| 44 | sign | 1 | PASS | 3196.804 | 1.0000 | 313 |
| 44 | verify | 1 | PASS | 971.599 | 1.0000 | 1029 |
| 65 | keygen | 1 | PASS | 1335.887 | 1.0000 | 749 |
| 65 | sign | 1 | PASS | 2082.102 | 1.0000 | 480 |
| 65 | verify | 1 | PASS | 1584.491 | 1.0000 | 631 |
| 87 | keygen | 1 | PASS | 2183.204 | 1.0000 | 458 |
| 87 | sign | 1 | PASS | 3070.302 | 1.0000 | 326 |
| 87 | verify | 1 | PASS | 2381.568 | 1.0000 | 420 |
| 44 | keygen | 40 | PASS | 784.316 | 0.9916 | 51000 |
| 44 | sign | 40 | PASS | 3214.024 | 0.9946 | 12445 |
| 44 | verify | 40 | PASS | 981.479 | 0.9899 | 40755 |
| 65 | keygen | 40 | PASS | 1344.647 | 0.9935 | 29748 |
| 65 | sign | 40 | PASS | 2093.222 | 0.9947 | 19109 |
| 65 | verify | 40 | PASS | 1589.072 | 0.9971 | 25172 |
| 87 | keygen | 40 | PASS | 2197.304 | 0.9936 | 18204 |
| 87 | sign | 40 | PASS | 3082.882 | 0.9959 | 12975 |
| 87 | verify | 40 | PASS | 2391.988 | 0.9956 | 16722 |

MLDSA_INC_AIV_FULLCHIP_DONE pass=18 fail=0
