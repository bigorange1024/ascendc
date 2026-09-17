# incubating Ops12 512/768 SIM Part A 进度

更新：11:23:51Z · pass_both=24/24 · fail=0 · running=`-`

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
| 768 | cube | pke-encrypt | PASS | PASS | 657095 | fix:prep k!=3 (was k!=4 empty SampleNTT/CBD) |
| 768 | cube | pke-decrypt | PASS | PASS | 493976 | fix:kem-fixture+cross_backend |
| 768 | cube | kem-keygen | PASS | PASS | 769133 | fix:NTT_BENCH+fixture+odd-bench-split |
| 768 | cube | kem-encaps | PASS | PASS | 725529 | fix:same prep k!=3 |
| 768 | cube | kem-decaps | PASS | PASS | 1235979 | fix:prep k!=3 + dk h/z offs 2336/2368 |
| 512 | aiv | pke-keygen | PASS | PASS | 411955 |  |
| 512 | aiv | pke-encrypt | PASS | PASS | 783627 |  |
| 512 | aiv | pke-decrypt | PASS | PASS | 283268 |  |
| 512 | aiv | kem-keygen | PASS | PASS | 472254 |  |
| 512 | aiv | kem-encaps | PASS | PASS | 826061 |  |
| 512 | aiv | kem-decaps | PASS | PASS | 1149493 |  |
| 512 | cube | pke-keygen | PASS | PASS | 363457 | retest2 |
| 512 | cube | pke-encrypt | PASS | PASS | 421250 | fix:fixture/c was zero placeholder; Host Alg.14→fixture |
| 512 | cube | pke-decrypt | PASS | PASS | 360934 | retest2 |
| 512 | cube | kem-keygen | PASS | PASS | 467996 | retest2 |
| 512 | cube | kem-encaps | PASS | PASS | 464641 |  |
| 512 | cube | kem-decaps | PASS | PASS | 844145 | retest |

实时：`live.txt` / `results.tsv`。
