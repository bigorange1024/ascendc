# probe-f204-aiv-ntt-verify-host-44

**Capability**：`C-DSA44-VERIFY-INTERNAL`（Host 孪生）  
**范围**：FIPS 204 Alg.8 `Verify_internal` · **ML-DSA-44**；**无** Alg.3。  
**参数**：`(k,ℓ)=(4,4)` · γ₁=2¹⁷ · γ₂=(q−1)/88 · ω=80 · ĉ=32 · pk=1312 · σ=2420。  
**向量**：ACVP `ML-DSA-sigVer-FIPS204` tg8（internal · externalMu=false · 15 条，含 reject）。  
**禁令**：未改 87/65 `probe-f204-aiv-ntt-verify-host{,-65}/`。

```bash
bash run.sh
```
