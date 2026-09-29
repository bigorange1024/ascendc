# STATUS — probe-f203-aiv-multi-inst-kem-decaps

| 项 | 值 |
|----|-----|
| 打开项 | **T23**（多实例并行；非算子内双 AIV） |
| 参数 | ML-KEM-1024（param=1024） |
| Launch | **1** · `AIV_ONLY` · `blockDim=MULTI_INST` |
| 默认 | `MULTI_INST=2`（门禁） |
| 满卡目标 | `MULTI_INST=40`（910B3 量级 AIV） |
| Host CPU | **PASS** · `MULTI_INST=2` · inst0/1 K max=0 |
| SIM | **待测** |
| NPU | **待测** |
| 升 Γ / 改 stable | **否** |

更新：2026-09-29
