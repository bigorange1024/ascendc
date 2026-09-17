# incubating Ops12 512/768 SIM Part A — 进度快照

更新：2026-09-17 10:55Z · **pass_both=18/24** · fail=6

## 总览

| 组 | pass_both | 备注 |
|----|-----------|------|
| 768 aiv ×6 | **6/6** | 全绿 |
| 512 aiv ×6 | **6/6** | 全绿 |
| 512 cube ×6 | **5/6** | 仅 pke-encrypt 仍 FAIL（c max≠0） |
| 768 cube ×6 | **1/6** | 仅 pke-decrypt PASS；KeyGen/Enc/Encaps/Decaps 设备跑通但对拍失败 |

## PASS ticks（cpu+SIM_DIRECT）

| 参数 | 路线 | 算子 | tick |
|------|------|------|------|
| 768 | aiv | pke-keygen | 760496 |
| 768 | aiv | pke-encrypt | 1255859 |
| 768 | aiv | pke-decrypt | 362704 |
| 768 | aiv | kem-keygen | 845585 |
| 768 | aiv | kem-encaps | 1332116 |
| 768 | aiv | kem-decaps | 1737932 |
| 768 | cube | pke-decrypt | 493973 |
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

## 剩余 FAIL（6）

| 算子 | 现象 | 方向 |
|------|------|------|
| 768 cube pke/kem-keygen | 设备跑通；ek/dk max_abs≈248/255 | Â/CBD/matvec k=3 几何残留 |
| 768 cube pke-encrypt / kem-encaps | Host c≡liboqs；设备 c max=255；Encaps K 可 PASS | 设备 Encrypt 路径 |
| 768 cube kem-decaps | 编译/verify 链 | 依赖 Encaps 路径 |
| 512 cube pke-encrypt | c vs liboqs max=255 | η1=3 / FO coins 路径 |

## 本轮已修要点

- aiv：参数化 derive 后 **12/12** 一次绿灯
- oracle：PKE → `liboqs_kem_fixture --param`
- `kem_ref.py`：`MLKEM_PARAM` 长度 + `--param`
- 768：`NTT_BENCH:-3`；PackOnePoly 多余 `}`；`kPrfBatch=6`
- 512：`a_hat4`→`a_hat16` symlink；PRF batch=4/out=192；cross_backend=liboqs

## 产物

- `results.tsv` / `MATRIX.md` / `live.txt` / `retest_live.txt`
- Runner：`run_part_a.sh` · `run_retest_cube.sh`
