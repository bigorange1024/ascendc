# STATUS — exp-fips203-mlkem-ntt-cann-mix-k4

| 项 | 内容 |
|----|------|
| **customspec** | [`exp-fips203-mlkem-ntt-cann-mix-k4-实现方案-customspec.pdf`](exp-fips203-mlkem-ntt-cann-mix-k4-实现方案-customspec.pdf) |
| **路线** | cann-ntt：`KERNEL_TYPE_MIX_AIC_1_2` · Cube `AicMmad` · 默认 `bench=4` |
| **自包含** | 核/tiling/脚本均在本目录；禁 `thirdparty/*` / `graph-tests/*` 编译依赖 |
| **参数** | `NTT_N=256` `NTT_Q=3329` `NTT_REF=kyber` `NTT_BENCH=4` `aicore=1` |

## 验证（2026-09-16）

```bash
bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
```

| 模式 | 结果 |
|------|------|
| CPU | **PASS** golden match（error ratio 0）；wall≈0.83s |
| SIM | **PASS** golden match；Total tick **11032**；wall≈2.44s |

日志：[`qa/artifacts/ntt-incubating-20260916/`](../../../../../qa/artifacts/ntt-incubating-20260916/)（`ntt-cann-cpu.log` · `ntt-cann-sim.log`）
