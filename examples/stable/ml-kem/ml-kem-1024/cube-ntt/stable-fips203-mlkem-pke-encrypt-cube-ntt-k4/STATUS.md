# STATUS — stable-fips203-mlkem-pke-encrypt-cube-ntt-k4

| 项 | 内容 |
|----|------|
| **customspec** | [`stable-fips203-mlkem-pke-encrypt-cube-ntt-k4-实现方案-customspec.pdf`](stable-fips203-mlkem-pke-encrypt-cube-ntt-k4-实现方案-customspec.pdf) |
| **baseline-registry** | [`docs/specs/fips203-mlkem1024-pke-encrypt-baseline-registry.md`](../../../../../../docs/specs/fips203-mlkem1024-pke-encrypt-baseline-registry.md) |
| **路线** | cube-ntt · 自 incubating `exp-fips203-mlkem-pke-encrypt-cube-ntt-k4` 复制晋级（2026-09-17） |
| **自包含** | 本目录完整副本；禁 incubating/graph-tests/ascendc-tests/thirdparty 编译依赖；仅 `library/shared` + CANN/`scripts/` 壳 |
| **参数组** | ML-KEM-1024（k=4） |

## 验证（2026-09-17 · SIM Part A）

```bash
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | 结果 |
|------|------|
| SIM | **PASS** vs liboqs max=0；Total tick **1004762** |
| KEM roundtrip | 见路线级 Part B（仅 KEM 三件套） |
| NPU | 本轮不做（待用户授权） |

日志：[`qa/artifacts/stable-ops12-sim-20260917/`](../../../../../../qa/artifacts/stable-ops12-sim-20260917/) · `enc-cube.log`
