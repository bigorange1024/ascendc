# STATUS — probe-f203-cube-multi-inst-kem-decaps-k3

| 项 | 值 |
|----|-----|
| 打开项 | **T23** cube 满卡 Decaps |
| 参数 | ML-KEM-768 · dk=2400 · c=1088 · K=32 |
| Launch | **1** · `MIX_AIC_1_2` · `blockDim=MULTI_INST` |
| 实例索引 | AIC：`GetBlockIdx()`；AIV：`GetBlockIdx()/2` |
| 默认 | `MULTI_INST=2` |
| 满卡目标 | `MULTI_INST=20` |
| Host CPU | **PASS** · `MULTI_INST=2` · 两路 K max=0 vs liboqs |
| SIM | **待测** |
| NPU | **待测** |
| 升 Γ / 改 stable | **否** |

## SyncAll

- `DecPhaseBody` / `EncComputePhaseBody` **内含 SyncAll** → **全体核必须进入**（含 inactive）。
- 业务工作用 `active` 门控；SyncAll 无条件。
- fused 阶段间 SyncAll 亦无条件。禁在任一 SyncAll 前 `return`。

更新：2026-09-29（CPU N=2 门禁绿）
