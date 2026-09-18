# Ops12 ML-KEM-512/768 · liboqs KEM roundtrip hooks

**日期**：2026-09-18  
**目标**：使 `scripts/stable_kem_liboqs_roundtrip.sh` 在 incubating Ops12 的 4 路线（512/768 × aiv/cube）上可用。

## 钩子约定（对齐 stable 1024 Ops12）

| 算子 | env | 行为 |
|------|-----|------|
| KeyGen | `KEM_KG_EXT_SEED=1` | 读 `input/kem_seed.bin`（64B=d‖z）；`run.sh` 在 wipe `input/` 前 preserve；golden via `liboqs_kem_ref --param` |
| Encaps | `EK_KEM_SRC` + `M_FILE` | 使用外喂 ek/m；golden c/K via liboqs encaps |
| Decaps | `DK_KEM_SRC`/`C_SRC`/`K_ENC_SRC`/`M_FILE`/`KEM_DECAPS_REJECT=1` | accept/reject；LUT 仍写；`run.sh` export `KEM_DECAPS_REJECT` |
| 全员 | `KEM_*_VERIFY=0` | RT 时跳过本地 verify（外层 `liboqs_kem_vs_ascendc_verify.py`） |

默认无 RT env 时仍走 Part A 单算子 fixture/`SEED_D` 路径。

## 变更文件（12 ops × gen_data + run.sh）

### gen_data.py

- `examples/incubating/ml-kem/ml-kem-512/aiv-ntt/exp-fips203-mlkem-kem-{keygen,encaps,decaps}-aiv-ntt-k2/scripts/gen_data.py`
- `examples/incubating/ml-kem/ml-kem-768/aiv-ntt/exp-fips203-mlkem-kem-{keygen,encaps,decaps}-aiv-ntt-k3/scripts/gen_data.py`
- `examples/incubating/ml-kem/ml-kem-512/cube-ntt/exp-fips203-mlkem-kem-{keygen,encaps,decaps}-cube-ntt-k2/scripts/gen_data.py`
- `examples/incubating/ml-kem/ml-kem-768/cube-ntt/exp-fips203-mlkem-kem-{keygen,encaps,decaps}-cube-ntt-k3/scripts/gen_data.py`

### run.sh

同 12 目录：`KEM_*_VERIFY` 跳过；KeyGen `KEM_KG_EXT_SEED` preserve；Decaps `KEM_DECAPS_REJECT` export。

## 尺寸

| param | ek | dk | c |
|-------|----|----|---|
| 512 | 800 | 1632 | 768 |
| 768 | 1184 | 2400 | 1088 |

## 冒烟（本轮）

```bash
MLKEM_PARAM=768 \
  KEYGEN_DIR=…/ml-kem-768/aiv-ntt/exp-…-keygen-aiv-ntt-k3 \
  ENCAPS_DIR=…/encaps-aiv-ntt-k3 DECAPS_DIR=…/decaps-aiv-ntt-k3 \
  CPU_TRIALS=1 SIM_TRIALS=0 NPU_TRIALS=0 \
  bash scripts/stable_kem_liboqs_roundtrip.sh
```

**结果**：`[SUCCESS]` — KeyGen/Encaps/Decaps accept/reject 全 `liboqs_kem_vs` max=0。

## Part B 全矩阵（2026-09-18）

`run_part_b.sh` → **4/4 PASS**（512/768 × aiv/cube · CPU+SIM_DIRECT）。见 `rt/SUMMARY.md` · `rt/results.tsv`。
