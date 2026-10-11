# SHA2 AscendC 优化矩阵（标量 → 图谱向量/批）

**日期**：2026-10-10  
**探针**：`ascendc-tests/probe-f205-sha2-toy`  
**库**：`library/shared/sha2_kernel/`（`sha256_scalar` / `sha512_scalar` / `sha256_mb`）  
**图谱**：`docs/notes/F205-SHA2-AscendC优化实验图谱.md`  
**原始 TSV**：`qa/2026-10/artifacts-sha2-opt-matrix-summary.tsv` · `/opt/cursor/artifacts/sha2-opt-matrix/`

## 1. 正确性

| 范围 | 结果 |
|------|------|
| 全部模式 × CPU | **PASS**（vs `hashlib.sha256` / `sha512`） |
| 全部模式 × SIM | **PASS** |
| 工程坑 | ccec `-O2` 会把大端装载收成 LLVM `bswap` → Ascend 后端 `Cannot select`；已用 `volatile` 逐字节装载/写出规避 |

## 2. SIM Total tick 证据表

判决阈值：相对对照 **≤−5%** → keep；**>+5%** → kill；正确性不过 → stop。

### 2.1 单流微优化（用例 `short_abc`，1 块）

| ID | tick | vs S0 | 判决 |
|----|-----:|------:|------|
| **S0** 标量 OneShot | **10209** | — | 标尺 |
| S3 轮×4 展开 | 10336 | +1.2% | **kill**（无收益） |
| S4 BE 字宽开关 | 10181 | −0.3% | **中性**（未达 −5%） |

### 2.2 state_seeded（同消息 `seed_rest` 公平对照）

| ID | tick | vs S0@seed_rest | 判决 |
|----|-----:|----------------:|------|
| S0 OneShot 全量 | 17156 | — | 对照 |
| **S1** SeedState+FromSeeded | **16020** | **−6.6%** | **keep** |

### 2.3 批（W2）

| ID | case | tick | 对照 | Δ | 判决 |
|----|------|-----:|------|--:|------|
| **B0** N×标量 | batch35 | **237410** | — | — | 批标尺 |
| B0 | batch32 | 217387 | — | — | MB 公平标尺 |
| M4 multi-buffer L=4 | batch32 | 278043 | B0@32 | **+27.9%** | **kill** |
| M8 multi-buffer L=8 | batch32 | 288773 | B0@32 | **+32.8%** | **kill** |
| PI UB 批壳负对照 | batch35 | 311129 | B0@35 | **+31.1%** | **kill**（负对照成立） |
| AIV blockDim=8 | batch35 | 42662 | B0@35 | （曾测） | **不做**（见下） |

**AIV / 多核**：用户拍板（2026-10-10）——**Batch 只在 1 个 AIV 上做**，不需要多核分片。AIV 行仅作历史探针记录，**不进入推荐路径**，也不再跟进 NPU 多核。

### 2.4 SHA-512

| ID | case | tick | 说明 |
|----|------|-----:|------|
| H512 | sha512_abc | 12694 | 标量镜像可用；未做 512 侧 MB |

## 3. 结论状态

> **NPU 已采齐**（stamp `sha2_npu_lean_20261010T170529Z`）。  
> **最终性能结论见** [`2026-10-10-SHA2-NPU单核lean矩阵.md`](2026-10-10-SHA2-NPU单核lean矩阵.md)。  
> 下文保留为 **SIM 历史对照**；默认实现以 NPU 章为准：**单核标量**。

### 3.1 SIM 曾暂定（已被 NPU 同方向确认）

| 场景 | SIM | NPU 最终 |
|------|-----|----------|
| **单用例** | S0；S1 微赚；S3/S4 无感 | 同；S1 实机仅 −1.4% |
| **Batch（单核）** | B0 优于 MB/PI | **盖章**（MB +19～25%，PI +37%） |
| **多 AIV** | 不做 | 不做 |

## 4. 复现

```bash
cd ascendc-tests/probe-f205-sha2-toy
SHA2_MODE=s0 bash run.sh -r cpu -v Ascend910B4
SHA2_MODE=s0 bash run.sh -r sim -v Ascend910B4
bash scripts/run_sha2_opt_matrix.sh
```
