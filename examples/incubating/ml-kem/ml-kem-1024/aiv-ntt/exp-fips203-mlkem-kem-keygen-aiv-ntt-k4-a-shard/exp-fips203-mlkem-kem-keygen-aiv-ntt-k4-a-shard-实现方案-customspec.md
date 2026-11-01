# ML-KEM-1024 KEM.KeyGen · aiv-ntt · SampleNTT 多核单用例分片 customspec

| 项 | 值 |
|----|-----|
| 路径 | `examples/incubating/ml-kem/ml-kem-1024/aiv-ntt/exp-fips203-mlkem-kem-keygen-aiv-ntt-k4-a-shard/` |
| 日期 | 2026-10-31 |
| 对照 | FIPS204 KeyGen Â-poly 分片 · FIPS205 Host 多段 launch · 禁设备 SyncAll |
| KPI | **单用例延迟**；本阶段用 **SIM Total tick** 作初步依据 |
| 核类型 | `KERNEL_TYPE_AIV_ONLY` |
| AI Core | 基线 `aiv=1`；分片段 `aiv=N`（建议 N∈{1,4,8,16}，Â 共 \(k^2=16\) poly） |

## 1. 为何值得做（与 F203 第一性原理对齐）

- Â = SampleNTT 共 **\(k^2=16\)** 路独立 SHAKE128+rej，数据依赖弱。
- 后续 CBD / NTT / matvec / 编码仍串行于 Body → **期望倍率低于理想核数倍**（类比 DSA Sign Â-shard ~1.3×；KeyGen Â 占比更高时可更好）。
- KPI = L1 单例延迟；非满核 MULTI_INST 每核一例。

## 2. 开关与语义

| 开关 | 含义 |
|------|------|
| `KEM_KEYGEN_A_SHARD=1` | 单槽；`MULTI_INST=N` = **分片核数** |
| （关） | 与 stable 同：`MULTI_INST=N` = 每核一例完整 KeyGen |

## 3. 阶段（禁 SyncAll；Host 段间 sync）

| phase | blockDim | 工作 |
|-------|----------|------|
| Prep | 1 | \(G(d\|k)\to\rho,\sigma\)；写 `meta`（ρ‖σ‖z） |
| AShard | N | 平坦下标 `t=p*k+j` 满足 `t%N==bid` 的 SampleNTT → GM Â |
| Body | 1 | CBD(s/e)→NTT→matvec→ek/dk 编码 |

## 4. meta GM

96B：`rho[32] ‖ sigma[32] ‖ z[32]`。

## 5. 验证

CPU liboqs 对拍 → SIM tick 矩阵（base N=1 vs A_SHARD N=4/8/16）。NPU/T_io 后置。

## 6. 同构树

- `…/ml-kem-512/…/exp-…-k2-a-shard`（\(k^2=4\)）
- `…/ml-kem-768/…/exp-…-k3-a-shard`（\(k^2=9\)）
