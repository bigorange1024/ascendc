# SHA2 NPU 单核 lean ΣTD 矩阵（最终性能结论）

**日期**：2026-10-10  
**机时**：HiDevLab `hidevlab-npu` / Ascend910B3 / `ASCEND_DEVICE_ID=0`  
**探针**：`ascendc-tests/probe-f205-sha2-toy`  
**脚本**：`scripts/hidevlab/sha2_npu_lean_taskdur.sh`  
**远端 stamp**：`/workspace/user_data/sha2_npu_lean_20261010T170529Z`  
**TSV**：`qa/2026-10/artifacts-sha2-npu-lean-summary.tsv`  
**口径**：Σ Task Duration（µs）← msprof `op_summary*.csv`；ops/s = 1e6/ΣTD；**禁 wall_sec**  
**形态**：单核 only（不做多核分片）

## 1. 正确性

全部 11 行：`run.sh -r npu` **PASS**（device 自检 + hashlib）。

## 2. NPU ΣTD 表

| mode | case | ΣTD (µs) | ops/s | 判决 |
|------|------|---------:|------:|------|
| **S0** | short_abc | **6.961** | 143658 | 单流标尺 |
| S3 | short_abc | 6.980 | 143266 | vs S0 **+0.3%** → kill |
| S4 | short_abc | 6.780 | 147493 | vs S0 **−2.6%** → 中性（未达 −5%） |
| S0 | seed_rest | 10.040 | 99602 | S1 公平对照 |
| S1 | seed_rest | 9.900 | 101010 | vs S0@seed **−1.4%** → 微赚、未达 −5%；**SLH 仍保留接口** |
| **B0** | batch35 | **112.102** | 8920 | 批标尺 |
| B0 | batch32 | 102.962 | 9712 | MB 公平标尺 |
| MB4 | batch32 | 122.803 | 8143 | vs B0@32 **+19.3%** → **kill** |
| MB8 | batch32 | 128.702 | 7769 | vs B0@32 **+25.0%** → **kill** |
| PI | batch35 | 153.543 | 6513 | vs B0@35 **+37.0%** → **kill** |
| H512 | sha512_abc | 7.760 | 128866 | 可用 |

## 3. 与 SIM 对照

| 命题 | SIM | NPU | 最终 |
|------|-----|-----|------|
| 批：B0 优于 MB/PI | 是 | **是** | **盖章：单核 N×标量** |
| S3/S4 微优化 | 无感 | 无感 | **不开** |
| S1 state_seeded | −6.6% | −1.4% | 实机微赚；作 SLH 胶水 **保留**，不作激进性能卖点 |
| 多核分片 | — | — | **不做**（产品） |

## 4. 最终锁定（实机后）

1. **默认实现 = 标量**（SHA-256/512 OneShot + 增量）。  
2. **Batch = 同一 AIV 上 N×标量**；禁 MB / UB 批壳 / 多核分片。  
3. **state_seeded**：接口保留（SLH `PK.seed` 首块）；微基准收益实机不大。  
4. SIM 曾给出的排序与 NPU **同方向**，现以 NPU 为本。

## 5. 复现

```bash
# 人侧 READY 后
HIDEVLAB_HOST=hidevlab-npu bash scripts/hidevlab/agent_connect.sh
bash scripts/hidevlab/sync_paths.sh ascendc-tests/probe-f205-sha2-toy library/shared/sha2_kernel scripts/hidevlab
HIDEVLAB_HOST=hidevlab-npu bash scripts/hidevlab/agent_connect.sh --exec '
  source /usr/local/Ascend/cann/set_env.sh
  export ASCEND_DEVICE_ID=0 ASCENDC_CASE_SUPPORTS_NPU=1
  cd /workspace/ascendc && bash scripts/hidevlab/sha2_npu_lean_taskdur.sh
'
```
