# exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard

ML-DSA-44 KeyGen · 将 SLH-DSA **多核单用例（V2）** 编排迁到矩阵**行分片**：

1. **PREP**（1 AIV）：ξ → ρ/ρ'/key · ExpandS · NTT(s₁)
2. **SHARD**（N AIV）：行 \(i \bmod N = \mathrm{bid}\) 的 Â·ŝ₁+s₂ → t/t₀
3. **REDUCE**（1 AIV）：拼 pk/sk

规格：[`exp-…-row-shard-实现方案-customspec.md`](exp-fips204-mldsa-keygen-aiv-ntt-44-row-shard-实现方案-customspec.md)
