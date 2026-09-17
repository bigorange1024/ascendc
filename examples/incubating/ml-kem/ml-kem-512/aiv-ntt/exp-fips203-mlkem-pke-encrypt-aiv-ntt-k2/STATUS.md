# STATUS — exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2

> Ops12 派生：ML-KEM-512 aiv-ntt-k2；未跑 CPU/SIM。

| 项 | 内容 |
|----|------|
| **customspec** | [`exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2-实现方案-customspec.pdf`](exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2-实现方案-customspec.pdf) |
| **路线** | aiv-ntt · 源自 Ops12 `AE-E` |
| **自包含** | 本目录完整副本；禁 graph-tests/ascendc-tests/thirdparty 编译依赖；仅 `library/shared` + CANN 壳 |
| **参数组** | ML-KEM-512（k=2） |

## 验证（2026-09-16）

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | 结果 |
|------|------|
| CPU | **PASS** golden≡liboqs；wall≈3.519s |
| SIM | **PASS** golden≡liboqs；Total tick **1885307**；wall≈282.3s |

日志：[`qa/artifacts/ops12-incubating-20260916/`](../../../../../../qa/artifacts/ops12-incubating-20260916/)（`exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2-cpu.log` · `exp-fips203-mlkem-pke-encrypt-aiv-ntt-k2-sim.log`）
