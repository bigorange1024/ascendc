# STATUS — probe-f204-aiv-ntt-intt-gather

| 项 | 值 |
|----|-----|
| 能力 | **`C-DSA-AIV-INTT`**（候选 · 新原语探针） |
| 融合证明 | `scripts/prove_fuse_scale.py` PASS（caddq 后 ≡ classic） |
| Host 表仿真 | `gen_intt_tables.py` PASS |
| CPU | **PASS** |
| SIM | **PASS** · Total tick **16261**（复跑 2026-09-28） |
| 末 N-pass | **核内不存在**（LUT+末层蝶形） |
| Golden | Dilithium `invntt_tomont` ∘ `caddq` |

更新：2026-09-28
