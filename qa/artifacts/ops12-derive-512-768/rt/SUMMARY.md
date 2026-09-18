# Ops12 incubating ML-KEM-512/768 · Part B KEM RT（CPU + SIM_DIRECT）

**日期**：2026-09-18  
**分支**：`cursor/kem-2launch-sticky-1534`  
**脚本**：`scripts/stable_kem_liboqs_roundtrip.sh`（`MLKEM_PARAM` + incubating Ops12 dirs）  
**驱动**：`qa/artifacts/ops12-derive-512-768/rt/run_part_b.sh`  
**墙钟**：`02:43:13Z` → `03:35:49Z`（约 52 min，4 路线串行）

## 结果：4/4 PASS

| param | route | mode | status |
|-------|-------|------|--------|
| 768 | aiv | cpu+sim | **PASS** |
| 768 | cube | cpu+sim | **PASS** |
| 512 | aiv | cpu+sim | **PASS** |
| 512 | cube | cpu+sim | **PASS** |

每路线 1×CPU + 1×SIM trial；每 trial：liboqs 随机 fixture → KeyGen → Encaps → Decaps accept → Decaps reject；`liboqs_kem_vs` max=0。

## 前置

- Part A SIM 单算子：**24/24 PASS**（`../sim/PROGRESS.md`）
- RT hooks：12× `gen_data.py` + `run.sh`（`../rt-hooks.md`）
  - `KEM_KG_EXT_SEED` / `EK_KEM_SRC`+`M_FILE` / `DK_KEM_SRC`+`C_SRC`+`KEM_DECAPS_REJECT`

## 复现

```bash
bash qa/artifacts/ops12-derive-512-768/rt/run_part_b.sh
# 或单路线：
MLKEM_PARAM=768 \
  KEYGEN_DIR=$PWD/examples/incubating/ml-kem/ml-kem-768/aiv-ntt/exp-fips203-mlkem-kem-keygen-aiv-ntt-k3 \
  ENCAPS_DIR=$PWD/examples/incubating/ml-kem/ml-kem-768/aiv-ntt/exp-fips203-mlkem-kem-encaps-aiv-ntt-k3 \
  DECAPS_DIR=$PWD/examples/incubating/ml-kem/ml-kem-768/aiv-ntt/exp-fips203-mlkem-kem-decaps-aiv-ntt-k3 \
  CPU_TRIALS=1 SIM_TRIALS=1 NPU_TRIALS=0 \
  bash scripts/stable_kem_liboqs_roundtrip.sh
```

## 产物

| 文件 | 说明 |
|------|------|
| `results.tsv` / `live.txt` | 矩阵汇总 |
| `{512,768}-{aiv,cube}.log` | 全量 RT 日志（本地；`*.log` gitignore） |
| `fx-{param}-{route}/` | liboqs fixture 根（可再生） |

## 未做（显式留待）

- **NPU** KEM RT（需开卡）
- stable 晋级（须用户明示 `#交付#`）
