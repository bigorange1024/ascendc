# T-MLDSA-87-KEYGEN · Probe · Device Gather aiv-ntt · 2026-09-28

## Verdict: PASS

设备 KeyGen_internal 主路径改为 Gather fwd+INTT；ACVP tc0 CPU+SIM 绿。

## Evidence

| 项 | 值 |
|----|-----|
| 探针 | `probe-f204-aiv-ntt-keygen-device/` |
| NTT | Gather（非标量） |
| CPU | PASS · pk/sk match |
| SIM | PASS · Total tick **4668183** |
| vs 标量 | 4850517 → 4668183（≈−3.8%） |

## Recommended next

不升 Γ。真 UB+Gather 合并 pipe / NPU Σus / 点积向量化另开。
