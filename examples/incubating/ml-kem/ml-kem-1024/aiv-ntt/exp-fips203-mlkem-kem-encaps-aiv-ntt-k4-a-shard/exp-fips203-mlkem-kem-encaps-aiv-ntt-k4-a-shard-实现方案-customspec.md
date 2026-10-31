# ML-KEM-1024 KEM.Encaps · aiv-ntt · SampleNTT 多核单用例分片 customspec

| 项 | 值 |
|----|-----|
| 路径 | `examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-encaps-aiv-ntt-k4-a-shard/` |
| 日期 | 2026-10-31 |
| 对照 | KeyGen `KEM_KEYGEN_A_SHARD` · FIPS204 Â-shard · 禁设备 SyncAll |
| KPI | **单用例延迟**；本阶段用 **SIM Total tick** |
| 核类型 | `KERNEL_TYPE_AIV_ONLY` |
| AI Core | 基线 `aiv=1`；分片段 `aiv=N`（Â 共 \(k^2=16\) poly） |

## 开关

| 开关 | 含义 |
|------|------|
| `KEM_ENCAPS_A_SHARD=1` | 单槽；`MULTI_INST=N` = **分片核数** |
| （关） | 与 stable 同：`MULTI_INST=N` = 每核一例完整 Encaps |

## 阶段（禁 SyncAll；Host 段间 sync）

| phase | blockDim | 工作 |
|-------|----------|------|
| Prep | 1 | ek→ρ 写 meta（轻量） |
| AShard | N | `t=p*k+j` 满足 `t%N==bid` 的 SampleNTT → GM Â |
| Body | 1 | FO+CBD+ByteDecode+NTT/matvec/pack c（Â 已在 GM） |

## meta GM

64B：`rho[32] ‖ pad`。

## 验证

CPU liboqs 对拍 → SIM tick（base N=1 vs A_SHARD N∈{4,8,9,16}）。NPU/T_io 后置。
