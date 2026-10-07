# STATUS — probe-f204-aiv-ntt-keygen-device

| 项 | 值 |
|----|-----|
| Launch | **1** · `AIV_ONLY` · `blockDim=1` |
| NTT | **Gather fwd + Gather-INTT（融 f）** |
| 算术 | **V1**：矩阵累加后 `InttPolyPreReduce32`（UB 向量 Reduce32）；Power2Round/Caddq **标量** |
| 默认 | **`KEYGEN_MEM=gm`**（`ub` 入口兼容，同 Gather） |
| Host CPU | **PASS**（ACVP ML-DSA-87 tc0 · Wire V2 试融后回退复测 2026-09-29） |
| SIM | **PASS** · Total tick **4406339**（**Wire V1 基线**；本波 P2R fuse REJECT 后未重跑 SIM，路径已回标量 P2R + CPU 复绿） |
| vs 嵌前 Gather | 4668183 → **4406339**（≈**−5.6%**） |
| vs 历史标量 UB | 4850517 → **4406339**（≈−9.2%） |
| 升 Γ | 否 |
| **NPU** | **PASS** · ACVP tc0 · lean ΣTD **2134.580 µs**（`dsa87_scalar_vector_npu_20260929T092557Z`；早先 `…083344Z` **2136.080 µs**） |

## 变更

- 2026-09-28：主路径 Gather NTT/INTT；去标量 zetas
- 2026-09-29：arith-vec W1 ADOPT → 融 Reduce32 入 INTT 入口（点积仍标量）
- 2026-09-29：试融 INTT 出口 Add+Caddq+Power2Round → SIM **4478937**（+1.6% vs Wire V1）→ **REJECT**；保持标量 Power2Round；回退后 CPU ACVP 复绿（本波未重跑 SIM）
- 2026-09-29：**NPU 上板** Wire V1 路径 ACVP+msprof PASS（2136.080 µs）

更新：2026-10-07
- 2026-10-07：HiDevLab NPU 正确性复跑 **PASS**（host wall_sec **2.866**；非 lean ΣTD）
