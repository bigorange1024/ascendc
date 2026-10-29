# ML-DSA-44 KeyGen · aiv-ntt · 多核行分片（V2 延迟）customspec

| 项 | 值 |
|----|-----|
| 路径 | `examples/incubating/ml-dsa/ml-dsa-44/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard/` |
| 日期 | 2026-10-29 |
| 对照 | FIPS205 `SLH_KEYGEN_LEAF_SHARD`（Host 多段 launch · 禁设备 SyncAll） |
| KPI | **单用例延迟**（一份 KeyGen）；非满核吞吐 |
| 核类型 | `KERNEL_TYPE_AIV_ONLY` |
| AI Core | **多档**：`aiv=1`（基线单 launch）· `aiv=N`（SHARD 段，`N∈{2,4}`，44 的 \(K=4\)） |

## 1. 命题

把 SLH-DSA V2「**一份用例跨多 AIV 分片降延迟**」迁到 ML-DSA KeyGen：  
对矩阵行 \(i=0..K-1\) 的 \(\hat{\mathbf{A}}_{i,:}\cdot\hat{\mathbf{s}}_1+\mathbf{s}_2\) 做 **行分片**；中间态留 GM；屏障 = Host `aclrtSynchronizeStream`（CPU 孪生：段间顺序 launch）。

## 2. 数学 / I/O（FIPS 204 KeyGen_internal）

| 阶段 | 输入 | 输出 | 并行 |
|------|------|------|------|
| **PREP** | \(\xi\) (32B) | \(\rho,\rho',\mathrm{key}\)、\(\mathbf{s}_1,\mathbf{s}_2,\hat{\mathbf{s}}_1\) → GM | **1 AIV** |
| **SHARD** | 上列 GM | 每核写所属行的 \(\mathbf{t}_1[i],\mathbf{t}_0[i]\) | **N AIV**；核 `bid` 拥有 \(i=\mathrm{bid},\,\mathrm{bid}+N,\ldots\) |
| **REDUCE** | \(\rho,\mathrm{key},\mathbf{t},\mathbf{t}_0,\mathbf{s}_1,\mathbf{s}_2\) | `pk`/`sk`（含 \(\mathrm{tr}=H(\mathrm{pk})\)） | **1 AIV**（仅 core0） |

基线（`DSA_KEYGEN_ROW_SHARD=0`）：与原 `exp-…-keygen-aiv-ntt-44` 相同，**1 launch × 完整 KeyGenInternal**。

Golden：ACVP `ML-DSA-keyGen-FIPS204/internalProjection.json` · parameterSet=`ML-DSA-44` · `RUN_ITERS=1`。

## 3. Host 编排（对齐 F205 V2）

```text
DSA_KEYGEN_ROW_SHARD=1 MULTI_INST=N RUN_ITERS=1
  launch PREP  blockDim=1  → sync
  launch SHARD blockDim=N  → sync
  launch REDUCE blockDim=1 → sync
```

- **禁**设备 `SyncAll` / SoftSync 跨核汇合。  
- 单槽：seed/pk/sk **一份**（`MULTI_INST` = 分片核数，**不是**多实例份数）。  
- SHAKE 置换：本用例 `shake_inc` 用 **`PermuteFast`**（对齐 SLH OneShot / F203 Sha3）。

## 4. AscendC 规划

| 项 | 选择 |
|----|------|
| 核 | AIV_ONLY · Gather aiv-ntt（复用 vendor 表） |
| GM workspace | 既有 s1/s2/t/t0/s1hat + **seed 材料区**（ρ‖ρ'‖key，120KiB 偏移） |
| 标量缺口 | ExpandA / ExpandS / rej / Power2Round / pack — 与基线同；本刀只改并行维 |
| API | `DataCopy`（pk/sk 落盘）· `GetBlockIdx` · Host `ICPU_RUN_KF` / `ACLRT_LAUNCH_KERNEL` |

## 5. 验证阶梯（本轮）

1. **CPU**：`ROW_SHARD=0` 与 `ROW_SHARD=1 MULTI_INST=4` 均对 ACVP golden。  
2. **SIM**：`ROW_SHARD=1 MULTI_INST=4` 对 golden。  
3. NPU ΣTD/T_io：后置（本轮不做）。

## 6. 非目标

- 不满核 `MULTI_INST` 吞吐版；不改 NTT 算法；不引入向量 SHA3 后端；不晋级 stable。
