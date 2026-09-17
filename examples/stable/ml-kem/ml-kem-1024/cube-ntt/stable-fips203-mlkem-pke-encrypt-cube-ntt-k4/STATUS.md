# STATUS — stable-fips203-mlkem-pke-encrypt-cube-ntt-k4

| 项 | 内容 |
|----|------|
| **customspec** | [`stable-fips203-mlkem-pke-encrypt-cube-ntt-k4-实现方案-customspec.pdf`](stable-fips203-mlkem-pke-encrypt-cube-ntt-k4-实现方案-customspec.pdf) |
| **baseline-registry** | [`docs/specs/fips203-mlkem1024-pke-encrypt-baseline-registry.md`](../../../../../../docs/specs/fips203-mlkem1024-pke-encrypt-baseline-registry.md) |
| **路线** | cube-ntt · 自 incubating `exp-fips203-mlkem-pke-encrypt-cube-ntt-k4` 复制晋级（2026-09-17） |
| **自包含** | 本目录完整副本；禁 incubating/graph-tests/ascendc-tests/thirdparty 编译依赖；仅 `library/shared` + CANN/`scripts/` 壳 |
| **参数组** | ML-KEM-1024（k=4） |
| **中文注释** | 自研 Python/C/AscendC：文件头 + 函数头 + 体内分段（与 incubating 同轮注释一并晋级；本轮按交付再核） |

## 验证（本轮门禁：SIM）

```bash
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | 结果 |
|------|------|
| SIM | *pending*（Part A 单算子 vs liboqs） |
| KEM roundtrip | *pending*（Part B；仅 KEM 三件套） |
| NPU | 本轮不做（待用户授权） |

复制源：`examples/incubating/ml-kem/ml-kem-1024/cube-ntt/exp-fips203-mlkem-pke-encrypt-cube-ntt-k4/`
