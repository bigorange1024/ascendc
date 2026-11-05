# STATUS — stable-fips203-mlkem-kem-decaps-cube-ntt-k3

| 项 | 内容 |
|----|------|
| **customspec** | [`stable-fips203-mlkem-kem-decaps-cube-ntt-k3-实现方案-customspec.pdf`](stable-fips203-mlkem-kem-decaps-cube-ntt-k3-实现方案-customspec.pdf) |
| **baseline-registry** | [`docs/specs/fips203-mlkem768-kem-decaps-baseline-registry.md`](../../../../../../docs/specs/fips203-mlkem768-kem-decaps-baseline-registry.md) |
| **路线** | cube-ntt · 自 incubating `exp-fips203-mlkem-kem-decaps-cube-ntt-k3` 复制晋级（2026-09-18 `#交付#`） |
| **自包含** | 本目录完整副本；禁 incubating/graph-tests/ascendc-tests/thirdparty 编译依赖；仅 `library/shared` + CANN/`scripts/` 壳 |
| **参数组** | ML-KEM-768（k=3） |

## 验证（2026-09-18 · SIM）

```bash
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | 结果 |
|------|------|
| CPU | **PASS** |
| SIM | **PASS** vs liboqs max=0；Total tick **1236087** |
| KEM roundtrip | **PASS**（Part B SIM；含 reject） |
| NPU | 本轮不做（用户延后） |

日志：[`qa/artifacts/stable-ops12-512-768-sim/`](../../../../../../qa/artifacts/stable-ops12-512-768-sim/)
