# STATUS — probe-f203-cube-multi-inst-kem-keygen

| 项 | 值 |
|----|-----|
| 打开项 | **T23** cube 满卡 |
| Launch | **1** · `MIX_AIC_1_2` · `blockDim=MULTI_INST` |
| 实例索引 | AIC：`GetBlockIdx()`；AIV：`GetBlockIdx()/2`（**勿**直接拿 AIV 全局号当 AIC） |
| 默认 | `MULTI_INST=2` |
| 满卡目标 | `MULTI_INST=20` |
| Host CPU | MIX 孪生极慢 / 易超时；**不以 CPU 为门禁** |
| SIM | **PASS** N=1 tick **1195679**；N=2 tick **1195898** · 两路 ek/dk max=0 |
| NPU | **待测**（`MULTI_INST=1..20`） |
| 升 Γ / 改 stable | **否** |

坑：误用 AIV `GetBlockIdx()` 当实例号 → AIV1 被当成 inactive → 跳过含 `SyncAll` 的 compute → **忙等死锁**。

更新：2026-09-25
