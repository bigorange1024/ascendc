# STATUS — probe-f204-aiv-ntt-keygen-device

| 项 | 值 |
|----|-----|
| Launch | **1** · `AIV_ONLY` · `blockDim=1` |
| NTT | **Gather fwd + Gather-INTT（融 f）** |
| 默认 | **`KEYGEN_MEM=gm`**（`ub` 入口兼容，同 Gather） |
| Host CPU | **PASS**（ACVP ML-DSA-87 tc0 · 2026-09-28） |
| SIM | **PASS** · Total tick **4668183**（wall ≈789s） |
| vs 标量 UB | 4850517 → **4668183**（≈−3.8%） |
| 升 Γ | 否 |

## 变更（2026-09-28）

- 主路径去掉标量 `zetas` NTT/INTT
- vendored `vendor/aiv_ntt/`；workspace 预填 fwd+intt 表
- 真 UB 零 GM + Gather 合并 pipe：另开

更新：2026-09-28
