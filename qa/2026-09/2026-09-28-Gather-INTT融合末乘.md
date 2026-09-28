# 2026-09-28 — Gather-INTT 融合末乘

## 决策

- 新探针 `ascendc-tests/probe-f204-aiv-ntt-intt-gather/`（`C-DSA-AIV-INTT`）。
- Dilithium `invntt_tomont` 末乘 f=41978 **融进最后一层** GS：`mont(f*(t+u))` / `mont((f⊙zeta)*(t-u))`；核内禁止独立 N-pass。
- Gather 布局 = 正向 author `L7..L0` 相对置换（正向表取逆）。
- **不**声称 Sign S4 全完成；CT warn 仅提示原语已绿。
- 禁 push；本地可 commit。

## 证据

| 项 | 结果 |
|----|------|
| `prove_fuse_scale.py` | PASS（caddq 后 ≡；bit-exact 57/64） |
| CPU | PASS |
| SIM | PASS · tick ≈16123 |

详：[`docs/notes/F204-ML-DSA-Gather-INTT-融合末乘实验.md`](../../docs/notes/F204-ML-DSA-Gather-INTT-融合末乘实验.md)
