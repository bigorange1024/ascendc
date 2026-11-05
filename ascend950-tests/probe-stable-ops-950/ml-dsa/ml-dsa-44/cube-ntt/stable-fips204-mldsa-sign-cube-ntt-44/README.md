# stable-fips204-mldsa-sign-cube-ntt-44

FIPS 204 **Sign_internal** · ML-DSA-44 · route=**cube-ntt** · incubating

**customspec**：`stable-fips204-mldsa-sign-cube-ntt-44-实现方案-customspec.md`  
**探针**：`ascendc-tests/probe-f204-cube-sign-device-44/`（已 vendor，禁编译期外链）

```bash
cd examples/incubating/ml-dsa/ml-dsa-44/cube-ntt/stable-fips204-mldsa-sign-cube-ntt-44
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

- `KERNEL_TYPE_MIX_AIC_1_2` · `sig_fused_1` · `blockDim=16`
- Host `A_expand.bin`；γ₂=/88；σ=2420B
- 仅 CPU+SIM；禁 NPU 门禁
