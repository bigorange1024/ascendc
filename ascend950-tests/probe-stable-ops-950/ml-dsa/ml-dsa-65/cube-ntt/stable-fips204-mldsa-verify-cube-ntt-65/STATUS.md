# STATUS — stable-fips204-mldsa-verify-cube-ntt-65

| 项 | 内容 |
|----|------|
| **路线** | cube-ntt · MIX · 自 incubating `exp-fips204-mldsa-verify-cube-ntt-65` 复制晋级（2026-10-07） |
| **自包含** | 本目录完整副本；禁外链 incubating 编译 |
| **参数组** | ML-DSA-65 · verify |
| **CPU** | PASS · MULTI_INST=1 · Ascend910B4 |
| **SIM** | PASS · `SIM_DIRECT=1` · accept **2878952** / reject **2531639** |
| **矩阵** | `mldsa_cube_stable_cpu_sim_20261007T190916Z` · 24/24 · [`qa/artifacts/2026-10-07-mldsa-cube-stable-cpu-sim/`](../../../../../../qa/artifacts/2026-10-07-mldsa-cube-stable-cpu-sim/) |
| **NPU** | incubating 已满核绿（§5.1）；本树未复采 |

## 验证

```bash
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=1 bash run.sh -r sim -v Ascend910B4
```
