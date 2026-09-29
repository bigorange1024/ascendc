# STATUS — probe-f203-aiv-multi-inst-kem-encaps-k2

| 项 | 值 |
|----|-----|
| 打开项 | **T23**（多实例并行 Encaps；非算子内双 AIV） |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=2`（门禁） |
| 满卡目标 | `MULTI_INST=40`（910B3 量级 AIV） |
| Host CPU | **待测** · `MULTI_INST=2` |
| SIM | **待测** |
| NPU | **待测** |
| 升 Γ / 改 stable | **否** |

更新：2026-09-29

- 2026-09-29：CPU MULTI_INST=2 PASS（liboqs）
