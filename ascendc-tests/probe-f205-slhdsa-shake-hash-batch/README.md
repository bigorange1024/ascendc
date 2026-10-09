# probe-f205-slhdsa-shake-hash-batch

SLH 批哈希砖块探针（`T-SLHDSA-SHAKE-VEC`）。

| `SLH_PROBE` | 含义 | 能力 |
|-------------|------|------|
| `bridge` | E1：短消息 ProcessInline batch | `C-SLHDSA-SHAKE-BATCH-BRIDGE` |
| `bridge_oneshot` | 公平基线：同用例 N×栈上 OneShot | （perf 对照） |
| `wots_leaf0` | E2/E3：WOTS+ PKgen leaf0 批 | `C-SLHDSA-WOTS-BATCH-SIM` |
| `fors_leaves` | E4：FORS k 路叶子 PRF+F 批 | `C-SLHDSA-FORS-BATCH-SIM` |
| `fors_leaves_serial` | E4 对照：ProcessInline batch=1 | （同族基线） |
| `fors_leaves_oneshot` | 公平基线：FORS 叶子全 OneShot | （perf 对照） |
| `sign_dispatch` | E5a：同核挂 WOTS+FORS 批（非完整 Sign） | 预备 · 不关 SIGN-VEC |

详见 [`STATUS.md`](STATUS.md)。
