# stable-fips204-mldsa-keygen-cube-ntt-44

FIPS 204 **KeyGen_internal** · ML-DSA-44 · route=**cube-ntt** · incubating

**customspec**：`stable-fips204-mldsa-keygen-cube-ntt-44-实现方案-customspec.md`  
**探针判决（只读）**：`ascendc-tests/probe-f204-cube-keygen-device-44/`（写码已一次性 vendor `vendor/cube_ntt/`，禁编译期外链）

## 跑法

```bash
cd examples/incubating/ml-dsa/ml-dsa-44/cube-ntt/stable-fips204-mldsa-keygen-cube-ntt-44
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

- 内核：`KERNEL_TYPE_MIX_AIC_1_2` · 1-launch `kg_fused_1` · `blockDim=16`
- 验收：ACVP internal tc0 · pk 1312B / sk 2560B · **仅 CPU+SIM**（禁 NPU 门禁）
- 旁证 tick（探针）：SIM **1929816**

## 自包含

见 `SELF_CONTAINED.md` · `vendor/cube_ntt/VENDOR.md`
