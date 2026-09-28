# STATUS — probe-f204-aiv-ntt-intt-gather

| 项 | 值 |
|----|-----|
| 能力 | **`C-DSA-AIV-INTT`**（候选 · 新原语探针） |
| 融合证明 | `scripts/prove_fuse_scale.py` PASS（caddq 后 ≡ classic） |
| Host 表仿真 | `gen_intt_tables.py` PASS |
| Golden | Dilithium `invntt_tomont` ∘ `caddq` · seed=1 · 单 poly |

## SIM A/B（Ascend910B4 · SIM_DIRECT · 同输入）

| `INTT_IMPL` | 实现 | 末 N-pass | Total tick | wall | 正确性 |
|-------------|------|-----------|------------|------|--------|
| **scalar** | Dilithium 标量 `invntt_tomont` | **有**（`f=41978` ×256） | **74373** | 11.9 s | PASS |
| **gather** | Gather GS + 末层融 f | **无**（LUT） | **16129** | 2.6 s | PASS |

相对标量：tick **≈4.61×**（74373/16129）；wall **≈4.5×**。

```bash
INTT_IMPL=scalar SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
INTT_IMPL=gather SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

更新：2026-09-28
