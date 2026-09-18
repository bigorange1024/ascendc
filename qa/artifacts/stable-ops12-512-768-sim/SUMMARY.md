# stable Ops12 ML-KEM-512/768 · SIM 验收（#交付#）

**日期**：2026-09-18  
**分支**：`cursor/kem-2launch-sticky-1534`  
**晋级**：`scripts/promote_ops12_512_768_to_stable.sh` · incubating `exp-*` → `examples/stable/.../stable-*` ×24  
**NPU**：本轮不做（用户延后一并测）

## Part A — 单算子 CPU + SIM_DIRECT：**24/24 PASS**

见 `results.tsv` · `live.txt`（`06:27Z`–`07:21Z`）。

## Part B — KEM RT CPU+SIM：**4/4 PASS**

见 `rt/results.tsv` · `rt/live.txt`（`07:21Z`–`08:13Z`）。  
每路线：liboqs 随机 → KeyGen → Encaps → Decaps accept → reject；`liboqs_kem_vs` max=0。

| param | route | cpu+sim |
|-------|-------|---------|
| 768 | aiv | PASS |
| 768 | cube | PASS |
| 512 | aiv | PASS |
| 512 | cube | PASS |

## 复现

```bash
bash qa/artifacts/stable-ops12-512-768-sim/run_part_a.sh
bash qa/artifacts/stable-ops12-512-768-sim/run_part_b.sh
```

## 目录

- `examples/stable/ml-kem/ml-kem-{512,768}/{cube-ntt,aiv-ntt}/stable-fips203-mlkem-*-k{2,3}/`
- registries：`docs/specs/fips203-mlkem{512,768}-*-baseline-registry.md`（已注现行交付）
