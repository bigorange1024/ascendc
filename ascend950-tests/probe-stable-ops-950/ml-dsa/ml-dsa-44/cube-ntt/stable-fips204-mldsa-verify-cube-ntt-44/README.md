# stable-fips204-mldsa-verify-cube-ntt-44

FIPS 204 **Verify_internal** · ML-DSA-44 · route=**cube-ntt** · incubating

```bash
cd examples/incubating/ml-dsa/ml-dsa-44/cube-ntt/stable-fips204-mldsa-verify-cube-ntt-44
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

须 **accept + reject** 双向量；γ₂ UseHint /88；Host `A_expand.bin`。
