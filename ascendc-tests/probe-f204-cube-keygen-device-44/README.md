# probe-f204-cube-keygen-device-44

ML-DSA-44 设备 `KeyGen_internal` · **cube-ntt** · **1-launch MIX fuse**（禁 aiv-ntt）。

**编排**：`kg_fused_1`（`MIX_AIC_1_2`，`blockDim=16` BAT tile）  
`Sample → SyncAll → CubeNTT(fwd) → SyncAll → Matvec → SyncAll → CubeINTT(inv) → SyncAll → Pack`  
INTT=仿 NTT 只换 LUT。

```bash
bash run.sh -r cpu -v Ascend910B4
bash run.sh -r sim -v Ascend910B4
```

能力目标：`C-DSA44-KEYGEN-CUBE`。CT：`T-MLDSA-CUBE-KEYGEN-WAVE`。
