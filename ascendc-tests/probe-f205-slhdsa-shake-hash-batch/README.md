# probe-f205-slhdsa-shake-hash-batch

SLH 批哈希砖块探针（`T-SLHDSA-SHAKE-VEC`）。

| `SLH_PROBE` | 含义 | 能力 |
|-------------|------|------|
| `bridge`（默认） | E1：短消息 batch SHAKE256→n | `C-SLHDSA-SHAKE-BATCH-BRIDGE` |
| `wots_leaf0` | E2/E3：WOTS+ PKgen leaf0 批调度 | `C-SLHDSA-WOTS-BATCH-SIM` |

| 项 | 值 |
|----|-----|
| 消息形参（bridge） | 64B → n=16 |
| WOTS | `len=35` · 1×PRF + 15×F + 1×T |
| 平台 | CPU + **SIM**（NPU 后置） |

## 验证

```bash
cd ascendc-tests/probe-f205-slhdsa-shake-hash-batch
SLH_BATCH=35 bash run.sh -r sim -v Ascend910B4
SLH_PROBE=wots_leaf0 SLH_PARAM=128f bash run.sh -r sim -v Ascend910B4
```

详见 [`STATUS.md`](STATUS.md)。
