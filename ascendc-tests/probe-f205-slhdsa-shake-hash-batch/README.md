# probe-f205-slhdsa-shake-hash-batch

SLH 批哈希砖块探针（`T-SLHDSA-SHAKE-VEC`）。

| `SLH_PROBE` | 含义 | 能力 |
|-------------|------|------|
| `bridge` | E1：短消息 ProcessInline batch（**1 AIV**） | `C-SLHDSA-SHAKE-BATCH-BRIDGE` |
| `bridge_oneshot` | **单核最优**：N×栈上 OneShot（**1 AIV**；`SLH_PARAM` 六组；Batch 统一 35） | （perf / 矩阵） |
| `bridge_oneshot_shard` | **P2a**：`MULTI_INST=N` 分片 OneShot（stride）；Host 汇总 `corePass` | 吞吐填满 · CPU 绿；SIM 多核见 STATUS |
| `bridge_process` | 多核 `Process()`（batch=35→**9 AIV**；CPU 绿 / SIM 未过） | （多核实验） |
| `wots_leaf0` | E2/E3：WOTS+ PKgen leaf0 批 | `C-SLHDSA-WOTS-BATCH-SIM` |
| `wots_leaf0_shard` | WOTS leaf0 · `MULTI_INST=N` chain 分片 · ProcessInline | NPU η≈15.5 @N=35 |
| `wots_leaf0_shard_pk` | 同上 + GM chain 槽；**两段 Host launch**（禁设备 SyncAll）→ core0 ShakeT PK；`SLH_HT_D` 可循环多层 | 签内归约；HT 稀释估 |
| `wots_ht_d_shard` | HT 量级：d=22×leaf0 chain 分片 | WotsSign 上界稀释估 |
| `wots_xmss_auth_shard` | HT auth：d=22×(1+2+4)=154×leaf0 分片 | XMSS auth 大头稀释估 |
| `fors_leaves` | E4：FORS k 路叶子 PRF+F 批 | `C-SLHDSA-FORS-BATCH-SIM` |
| `fors_leaves_shard` | FORS 同层 · `MULTI_INST=N` 树 stride 分片 · ProcessInline | NPU η≈7.54 @N=33 |
| `fors_leaves_serial` | E4 对照：ProcessInline batch=1 | （同族基线） |
| `fors_leaves_oneshot` | 公平基线：FORS 叶子全 OneShot | （perf 对照） |
| `sign_dispatch` | E5a：同核挂 WOTS+FORS 批（非完整 Sign） | 预备 · 不关 SIGN-VEC |
| `sign_dispatch_shard` | E5a 分片：WOTS+FORS 同 launch stride | Sign 热路径包 · 稀释估 |

详见 [`STATUS.md`](STATUS.md)。
