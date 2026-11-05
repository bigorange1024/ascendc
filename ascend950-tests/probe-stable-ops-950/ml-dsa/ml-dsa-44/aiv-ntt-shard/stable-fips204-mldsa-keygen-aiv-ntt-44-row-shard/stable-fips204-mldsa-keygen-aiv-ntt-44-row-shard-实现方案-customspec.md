# ML-DSA-44 KeyGen · aiv-ntt · 多核分片（V2 延迟）customspec

| 项 | 值 |
|----|-----|
| 路径 | `examples/stable/ml-dsa/ml-dsa-44/aiv-ntt-shard/stable-fips204-mldsa-keygen-aiv-ntt-44-row-shard/` |
| 日期 | 2026-10-29（修订：Â-poly + PREP-S） |
| 对照 | FIPS205 Host 多段 launch · 禁设备 SyncAll |
| KPI | **单用例延迟**；SIM Total tick 作初步依据 |
| 核类型 | `KERNEL_TYPE_AIV_ONLY` |
| AI Core | 基线 `aiv=1`；分片段 `aiv=N`（行：N≤4；Â-poly：N≤16；PREP-S：N≤8） |

## 1. 模式

| 开关 | 含义 |
|------|------|
| `DSA_KEYGEN_ROW_SHARD` | 按行边 ExpandA 边 matvec（N≤K） |
| `DSA_KEYGEN_POLY_SHARD` | Â 的 \(K\cdot L\) poly 先写入 GM，再行列 matvec |
| `DSA_KEYGEN_PREP_SHARD` | PREP 拆 seed(1) + ExpandS/NTT 分片(N) |
| （互斥）ROW 与 POLY | 不可同时开 |

## 2. 阶段（poly+prep 全开）

| phase | blockDim | 工作 |
|-------|----------|------|
| PrepSeed | 1 | ξ→ρ/ρ'/key |
| PrepSShard | N | s₁/s₂ Expand + NTT(s₁) |
| APolyShard | N | 16 路 ExpandA → GM Â |
| RowMatvec | min(N,K) | 读 Â · ŝ₁ + s₂ → t/t₀ |
| Reduce | 1 | 拼 pk/sk |

行模式：Prep（或 PrepSeed+PrepS）→ RowShard → Reduce。

## 3. Workspace

- 既有 s1/s2/t/t0/s1hat + NTT 表  
- **Â 矩阵** `kWsAMat`：\(K\cdot L\cdot N\) int32（44→4096 words）  
- seed 材料：120KiB 字节区  

## 4. 验证

CPU+SIM ACVP；SIM tick 矩阵见 daylog。NPU/T_io 后置。
