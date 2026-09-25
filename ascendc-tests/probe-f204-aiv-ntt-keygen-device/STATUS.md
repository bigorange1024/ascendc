# STATUS — probe-f204-aiv-ntt-keygen-device

| 项 | 值 |
|----|-----|
| 能力 | `C-DSA87-KEYGEN` 设备证据（route=aiv-ntt） |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` |
| 内存 | **UB 驻留**（`TBuf<VECCALC>` ≈50KB / 192KB）；**计算段零 GM**；仅书挡 `DataCopy` seed IN / pk·sk OUT |
| 实现 | 设备 SHAKE + 标量 NTT（非 Gather aiv-ntt 性能终态） |
| Host CPU | **PASS**（ACVP tc0） |
| SIM | **PASS** · Total tick **4850517**（UB 改写后） |
| Golden | ACVP ML-DSA-87 首向量 |
| cannbot | `thirdparty/cannbot-skills`：`npu-arch` + `ascendc-api-best-practices`（api-buffer / api-datacopy） |
| 升 Γ | 否 |

对照（同探针、同 ACVP tc0）：
- 此前 GM spill 标量：tick ≈4798114
- 现 UB 驻留：tick ≈4850517（量级同；路径改为无中间 GM）

更新：2026-09-25
