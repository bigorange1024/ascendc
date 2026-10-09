# probe-f205-slhdsa-shake-hash-batch

SLH 批哈希砖块探针（`T-SLHDSA-SHAKE-VEC`）。

| `SLH_PROBE` | 含义 | 能力 |
|-------------|------|------|
| `bridge` | E1：短消息 batch SHAKE256→n | `C-SLHDSA-SHAKE-BATCH-BRIDGE` |
| `wots_leaf0` | E2/E3：WOTS+ PKgen leaf0 批 | `C-SLHDSA-WOTS-BATCH-SIM` |
| `fors_leaves` | E4：FORS k 路叶子 PRF+F 批 | `C-SLHDSA-FORS-BATCH-SIM` |
| `fors_leaves_serial` | E4 对照：同逻辑 batch=1 循环 | （tick 基线） |
| `sign_dispatch` | E5a：同核挂 WOTS+FORS 批（非完整 Sign） | 预备 · 不关 SIGN-VEC |

详见 [`STATUS.md`](STATUS.md)。
