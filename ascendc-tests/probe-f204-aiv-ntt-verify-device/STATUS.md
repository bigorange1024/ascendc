# STATUS — probe-f204-aiv-ntt-verify-device

| 项 | 值 |
|----|-----|
| capability | `C-DSA87-VERIFY-INTERNAL` · Device 1-launch · **综合最优 = E2 fuse** |
| Launch | **1** · `AIV_ONLY` · `blockDim=1` |
| 默认 | `VERIFY_NTT=aiv` · `VERIFY_EXP=baseline` |
| CPU baseline | accept tc169 + reject tc166 **PASS** |
| SIM 最优 | accept tick **5061929**（E2） |
| SIM reject（E2） | tick **4981324** **PASS** |
| 升 Γ / incubating | 否 |
| CT | `T-MLDSA-87-VERIFY` · **`next_action=Stop`** · V3c Reviewer PASS |
| **下一刀** | **NPU V4**（用户 2026-09-29 安排上机）：`VERIFY_EXP=baseline bash run.sh -r npu -v <SOC>` |

## NPU 上机（V4 · 待跑）

```bash
cd ascendc-tests/probe-f204-aiv-ntt-verify-device
VERIFY_EXP=baseline bash run.sh -r npu -v Ascend910B3
VERIFY_TC=reject VERIFY_EXP=baseline bash run.sh -r npu -v Ascend910B3
```

禁：SIM tick 冒充 NPU µs；升 Γ。

| ID | 配置 | tick | Δ | 判决 |
|----|------|------|---|------|
| E0 | scalar | 5477495 | +8.21% | 基线 |
| E1 | Gather | 5156544 | +1.87% | ADOPT→被 E2 取代 |
| E2 | +UseHint fuse | **5061929** | — | **默认** |
| E3 | pw_v2b | 5527864 | +9.20% | REJECT |
| E4 | pw_v2a | 5937990 | +17.31% | REJECT |
| E5 | pack_w1 vec | 5183805 | +2.41% | REJECT |
| E6 | chknorm vec | 5116388 | +1.08% | REJECT |
| E7 | ExpandA pre | 6109336 | +20.69% | REJECT |
| E8 | combo | =E2 | — | 无新 ADOPT |

证据：`/opt/cursor/artifacts/verify-sim-matrix-results.txt` · `verify-e-*-sim.log` · `verify-v3b-sim-*.log`。  
矩阵文：`docs/notes/F204-ML-DSA-87-Verify_internal-单核优化SIM矩阵.md`。

更新：2026-10-07
- 2026-10-07：HiDevLab NPU 正确性复跑 **PASS**（host wall_sec **2.862**；非 lean ΣTD）
