# incubating Ops12 512/768 SIM Part A — 进度快照

更新：2026-09-17 11:24Z · **pass_both=24/24** · fail=0

## PASS (cpu + SIM_DIRECT)
| 参数 | 路线 | 算子 | tick | note |
|------|------|------|------|------|
| 768 | aiv | pke-keygen | 760496 | pre |
| 768 | aiv | pke-encrypt | 1255859 | pre |
| 768 | aiv | pke-decrypt | 362704 |  |
| 768 | aiv | kem-keygen | 845585 |  |
| 768 | aiv | kem-encaps | 1332116 |  |
| 768 | aiv | kem-decaps | 1737932 |  |
| 768 | cube | pke-keygen | 627919 | fix:brace+NTT_BENCH+fixture+odd-bench-split |
| 768 | cube | pke-encrypt | 657095 | fix:prep k!=3 (was k!=4 empty SampleNTT/CBD) |
| 768 | cube | pke-decrypt | 493976 | fix:kem-fixture+cross_backend |
| 768 | cube | kem-keygen | 769133 | fix:NTT_BENCH+fixture+odd-bench-split |
| 768 | cube | kem-encaps | 725529 | fix:same prep k!=3 |
| 768 | cube | kem-decaps | 1235979 | fix:prep k!=3 + dk h/z offs 2336/2368 |
| 512 | aiv | pke-keygen | 411955 |  |
| 512 | aiv | pke-encrypt | 783627 |  |
| 512 | aiv | pke-decrypt | 283268 |  |
| 512 | aiv | kem-keygen | 472254 |  |
| 512 | aiv | kem-encaps | 826061 |  |
| 512 | aiv | kem-decaps | 1149493 |  |
| 512 | cube | pke-keygen | 363457 | retest2 |
| 512 | cube | pke-encrypt | 421250 | fix:fixture/c was zero placeholder; Host Alg.14→fixture |
| 512 | cube | pke-decrypt | 360934 | retest2 |
| 512 | cube | kem-keygen | 467996 | retest2 |
| 512 | cube | kem-encaps | 464641 |  |
| 512 | cube | kem-decaps | 844145 | retest |

## Encrypt-family root causes (final)
- 768: `EncPrepPhaseBody` still `k!=4` → empty SampleNTT/CBD → c1 zeros; fixed to `k!=3`.
- 768 decaps: dk h/z offsets 2336/2368 (was 1024 sizes).
- 512 encrypt: fixture `c.bin` zero placeholder; Host Alg.14 written as oracle (HOTSPOT: no liboqs PKE-512).

Reports: `fix-768-cube.md`, `fix-512-cube-encrypt.md`.
