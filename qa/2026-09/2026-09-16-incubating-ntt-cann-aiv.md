# 2026-09-16 — incubating 双路线 NTT 预研（cann-mix / aiv-only）

**流程**：ascendc-impl-spec → customspec PDF → pre-research 自包含实现（禁 thirdparty 编译依赖）。

| 用例 | customspec | CPU | SIM tick |
|------|------------|-----|----------|
| [`exp-fips203-mlkem-ntt-cann-mix-k4`](../../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-ntt-cann-mix-k4/) | [pdf](../../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-ntt-cann-mix-k4/exp-fips203-mlkem-ntt-cann-mix-k4-实现方案-customspec.pdf) | PASS | **11032**（bench=4） |
| [`exp-fips203-mlkem-ntt-aiv-only-k4`](../../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-ntt-aiv-only-k4/) | [pdf](../../examples/incubating/ml-kem/ml-kem-1024/exp-fips203-mlkem-ntt-aiv-only-k4/exp-fips203-mlkem-ntt-aiv-only-k4-实现方案-customspec.pdf) | PASS | **7820**（单 poly） |

原作者包已授权；代码落在 incubating，不链 `thirdparty/` / `graph-tests/`。
