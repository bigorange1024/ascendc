# STATUS — exp-fips203-mlkem-ntt-aiv-only-k4

| 项 | 内容 |
|----|------|
| **customspec** | [`exp-fips203-mlkem-ntt-aiv-only-k4-实现方案-customspec.pdf`](exp-fips203-mlkem-ntt-aiv-only-k4-实现方案-customspec.pdf) |
| **路线** | aiv-ntt：`KERNEL_TYPE_AIV_ONLY` · 单 poly · Gather 蝶形 |
| **自包含** | 核/表/脚本均在本目录；禁 `thirdparty/ntt` 编译依赖 |
| **参数** | `n=256` `q=3329` `aiv=1` / `blockDim=1` |

## 验证（2026-09-16）

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | 结果 |
|------|------|
| CPU | **PASS** golden match；wall≈1.0s |
| SIM | **PASS** golden match；Total tick **7820**；wall≈1.45s |

日志：[`qa/artifacts/ntt-incubating-20260916/`](../../../../../qa/artifacts/ntt-incubating-20260916/)（`ntt-aiv-cpu.log` · `ntt-aiv-sim.log`）
