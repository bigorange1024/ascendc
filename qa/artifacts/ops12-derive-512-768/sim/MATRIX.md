# incubating Ops12 512/768 SIM Part A 进度

更新：10:59:11Z · pass_both=20/24 · fail=4 · running=`-`

门禁：每算子 `cpu` + `SIM_DIRECT=1 sim`；liboqs max=0。
Runner：`run_part_a.sh`（tmux `sim-ops12-512-768`）。

| 参数 | 路线 | 算子 | CPU | SIM | tick | 备注 |
|------|------|------|-----|-----|------|------|
| 768 | aiv | pke-keygen | PASS | PASS | 760496 | pre |
| 768 | aiv | pke-encrypt | PASS | PASS | 1255859 | pre |
| 768 | aiv | pke-decrypt | PASS | PASS | 362704 |  |
| 768 | aiv | kem-keygen | PASS | PASS | 845585 |  |
| 768 | aiv | kem-encaps | PASS | PASS | 1332116 |  |
| 768 | aiv | kem-decaps | PASS | PASS | 1737932 |  |
| 768 | cube | pke-keygen | PASS | PASS | 627919 | fix:brace+NTT_BENCH+fixture+odd-bench-split |
| 768 | cube | pke-encrypt | FAIL | SKIP |  | fix:c1 all-zero after odd-bench; encrypt path blocker |
| 768 | cube | pke-decrypt | PASS | PASS | 493976 | fix:kem-fixture+cross_backend |
| 768 | cube | kem-keygen | PASS | PASS | 769133 | fix:NTT_BENCH+fixture+odd-bench-split |
| 768 | cube | kem-encaps | FAIL | SKIP |  | fix:same encrypt c path; K_max=0 but c wrong |
| 768 | cube | kem-decaps | FAIL | SKIP |  | fix:fixture+verify ok; K wrong via broken re-encrypt |
| 512 | aiv | pke-keygen | PASS | PASS | 411955 |  |
| 512 | aiv | pke-encrypt | PASS | PASS | 783627 |  |
| 512 | aiv | pke-decrypt | PASS | PASS | 283268 |  |
| 512 | aiv | kem-keygen | PASS | PASS | 472254 |  |
| 512 | aiv | kem-encaps | PASS | PASS | 826061 |  |
| 512 | aiv | kem-decaps | PASS | PASS | 1149493 |  |
| 512 | cube | pke-keygen | PASS | PASS | 363457 | retest2 |
| 512 | cube | pke-encrypt | FAIL | SKIP |  | retest |
| 512 | cube | pke-decrypt | PASS | PASS | 360934 | retest2 |
| 512 | cube | kem-keygen | PASS | PASS | 467996 | retest2 |
| 512 | cube | kem-encaps | PASS | PASS | 464641 |  |
| 512 | cube | kem-decaps | PASS | PASS | 844145 | retest |

实时：`live.txt` / `results.tsv`。
