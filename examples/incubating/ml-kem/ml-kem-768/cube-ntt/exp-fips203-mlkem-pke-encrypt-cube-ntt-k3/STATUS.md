# STATUS — exp-fips203-mlkem-pke-encrypt-cube-ntt-k3

| 项 | 内容 |
|----|------|
| **customspec** | [`exp-fips203-mlkem-pke-encrypt-cube-ntt-k3-实现方案-customspec.pdf`](exp-fips203-mlkem-pke-encrypt-cube-ntt-k3-实现方案-customspec.pdf) |
| **路线** | cube-ntt · 源自 Ops12 `EN16` |
| **自包含** | 本目录完整副本；禁 graph-tests/ascendc-tests/thirdparty 编译依赖；仅 `library/shared` + CANN 壳 |
| **参数组** | ML-KEM-768（k=3）；由 1024 cube-ntt Ops12 派生 |

## 验证

**状态**：Ops12 派生脚手架（k=3 / du=10 / dv=4）；**未跑** CPU/SIM（主控顺序测）。
