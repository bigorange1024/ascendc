# STATUS — probe-f203-cube-multi-inst-kem-encaps-k3

| 项 | 值 |
|----|-----|
| 打开项 | **T23** cube Encaps 满卡 |
| 参数 | ML-KEM-768（param=768） |
| Launch | **1** · `MIX_AIC_1_2` · `blockDim=MULTI_INST` |
| 实例索引 | AIC：`GetBlockIdx()`；AIV：`GetBlockIdx()/2`（**勿**直接拿 AIV 全局号当 AIC） |
| 默认 | `MULTI_INST=2` |
| 满卡目标 | `MULTI_INST=20` |
| Host CPU | **PASS** N=2 · c/K max=0 (2026-09-29) |
| SIM | 待测 |
| NPU | 待测 |
| 升 Γ / 改 stable | **否** |

坑：误用 AIV `GetBlockIdx()` 当实例号 → AIV1 被当成 inactive → 跳过含 `SyncAll` 的路径 → **忙等死锁**。
禁在 SyncAll 前 `return`（inactive 核用 `u=0` 指针但 `if (active)` 跳过工作）。

更新：2026-09-29
