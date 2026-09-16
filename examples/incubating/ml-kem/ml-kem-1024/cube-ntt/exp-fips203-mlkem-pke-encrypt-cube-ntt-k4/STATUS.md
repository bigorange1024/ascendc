# STATUS — exp-fips203-mlkem-pke-encrypt-cube-ntt-k4

| 项 | 内容 |
|----|------|
| **customspec** | [`exp-fips203-mlkem-pke-encrypt-cube-ntt-k4-实现方案-customspec.pdf`](exp-fips203-mlkem-pke-encrypt-cube-ntt-k4-实现方案-customspec.pdf) |
| **路线** | cube-ntt · 源自 Ops12 `EN16` |
| **自包含** | 本目录完整副本；禁 graph-tests/ascendc-tests/thirdparty 编译依赖；仅 `library/shared` + CANN 壳 |
| **参数组** | ML-KEM-1024（k=4） |

## 验证（2026-09-16）

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | 结果 |
|------|------|
| CPU | **PASS** golden≡liboqs；wall≈1.826s |
| SIM | **PASS** golden≡liboqs；Total tick **1004940**；wall≈171.3s |

日志：[`qa/artifacts/ops12-incubating-20260916/`](../../../../../../qa/artifacts/ops12-incubating-20260916/)（`exp-fips203-mlkem-pke-encrypt-cube-ntt-k4-cpu.log` · `exp-fips203-mlkem-pke-encrypt-cube-ntt-k4-sim.log`）
