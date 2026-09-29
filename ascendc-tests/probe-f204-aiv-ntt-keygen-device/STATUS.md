# STATUS — probe-f204-aiv-ntt-keygen-device

| 项 | 值 |
|----|-----|
| Launch | **1** · `AIV_ONLY` · `blockDim=1` |
| NTT | **Gather fwd + Gather-INTT（融 f）** |
| 算术 | **V1**：矩阵累加后 `InttPolyPreReduce32`（UB 向量 Reduce32） |
| 默认 | **`KEYGEN_MEM=gm`**（`ub` 入口兼容，同 Gather） |
| Host CPU | **PASS**（ACVP ML-DSA-87 tc0 · Wire 后 2026-09-29 复测） |
| SIM | **PASS** · Total tick **4406339**（wall ≈668s · 2026-09-29） |
| vs 嵌前 Gather | 4668183 → **4406339**（≈**−5.6%**） |
| vs 历史标量 UB | 4850517 → **4406339**（≈−9.2%） |
| 升 Γ | 否 |

## 变更

- 2026-09-28：主路径 Gather NTT/INTT；去标量 zetas
- 2026-09-29：arith-vec W1 ADOPT → 融 Reduce32 入 INTT 入口（点积仍标量）

更新：2026-09-29
