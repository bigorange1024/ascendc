# incubating Ops12 512/768 SIM Part A — 进度快照

更新：2026-09-17 10:59Z · **pass_both=20/24** · fail=4

## PASS
| 参数 | 路线 | 算子 | tick |
|------|------|------|------|
| 768 | aiv | pke-keygen | 760496 |
| 768 | aiv | pke-encrypt | 1255859 |
| 768 | aiv | pke-decrypt | 362704 |
| 768 | aiv | kem-keygen | 845585 |
| 768 | aiv | kem-encaps | 1332116 |
| 768 | aiv | kem-decaps | 1737932 |
| 768 | cube | pke-keygen | 627919 |
| 768 | cube | pke-decrypt | 493976 |
| 768 | cube | kem-keygen | 769133 |
| 512 | aiv | pke-keygen | 411955 |
| 512 | aiv | pke-encrypt | 783627 |
| 512 | aiv | pke-decrypt | 283268 |
| 512 | aiv | kem-keygen | 472254 |
| 512 | aiv | kem-encaps | 826061 |
| 512 | aiv | kem-decaps | 1149493 |
| 512 | cube | pke-keygen | 363457 |
| 512 | cube | pke-decrypt | 360934 |
| 512 | cube | kem-keygen | 467996 |
| 512 | cube | kem-encaps | 464641 |
| 512 | cube | kem-decaps | 844145 |

## FAIL
| 参数 | 路线 | 算子 | cpu | sim |
|------|------|------|-----|-----|
| 768 | cube | pke-encrypt | FAIL | SKIP |
| 768 | cube | kem-encaps | FAIL | SKIP |
| 768 | cube | kem-decaps | FAIL | SKIP |
| 512 | cube | pke-encrypt | FAIL | SKIP |

门禁：cpu + SIM_DIRECT sim；liboqs max=0。
