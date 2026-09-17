# STATUS — exp-fips203-mlkem-pke-encrypt-aiv-ntt-k3

| 项 | 内容 |
|----|------|
| **customspec** | [`exp-fips203-mlkem-pke-encrypt-aiv-ntt-k3-实现方案-customspec.pdf`](exp-fips203-mlkem-pke-encrypt-aiv-ntt-k3-实现方案-customspec.pdf) |
| **路线** | aiv-ntt · 源自 Ops12 `AE-E` |
| **自包含** | 本目录完整副本；禁 graph-tests/ascendc-tests/thirdparty 编译依赖；仅 `library/shared` + CANN 壳 |
| **参数组** | ML-KEM-768（k=3） |

## 验证

**派生中（未跑 CPU/SIM）**：参数已按 ML-KEM-768（k=3, η1=2, du=10, dv=4）改写；待主控顺序验收。
