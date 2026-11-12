# F204 · ML-DSA Cube Sign/Verify · ExpandA 后 Ascend950PR 重测

**日期**：2026-11-11  
**状态**：**DONE** · stamp `20261111T111507Z` · reject 3/3 + lean **12/12 PASS**  
**机**：HiDevLab **950PR**（`hidevlab-npu` / `100.107.12.124`），非 CANNLab 910B3。  
**写回**：[`PERF-950PR-probe-stable-ops-lean.md`](../../ascend950-tests/PERF-950PR-probe-stable-ops-lean.md) §3/§4 Cube Sign/Verify（满核 **N=28**）。

## 范围

| 含 | 不含 |
|----|------|
| Cube **Sign/Verify** 44/65/87 · reject 正确性 | AIV / KeyGen / shard |
| lean ΣTD：MI=1 + 满核 **N=28**（950 真 AIC） | 旧表 N=20 欠填核（已替换 SV 行） |
| 旁注 T_io | 批处理 ops/s 混表 |

## 结果（ΣTD µs）

| 算子 | MI=1 新 | 旧 Host-Â | Δ | 满核 N=28 |
|------|--------:|----------:|--:|----------:|
| 44 sign | 3087.2 | 2664.5 | **+16%** | 3379.2 |
| 44 verify | 1267.4 | 855.66 | **+48%** | 1375.8 |
| 65 sign | 2383.7 | 1608.7 | **+48%** | 2550.1 |
| 65 verify | 2003.6 | 1225.1 | **+64%** | 2105.3 |
| 87 sign | 3649.2 | 2213.6 | **+65%** | 3841.5 |
| 87 verify | 2965.5 | 1548.5 | **+92%** | 3099.5 |

读数：设备 ExpandA 计入墙后 Cube SV 升高；相对同表 AIV Sign/Verify **全面变慢**（与 910B3 同叙事）。Host `MULTI_INST` 上限已提到 **28**。

## 入口（复跑）

```bash
bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh --check-paths
# 卡上（已有 bin 可 SKIP_BUILD=1；改码后 SKIP_BUILD=0，BUDGET_CASE 默认 7200）
HIDEVLAB_HOST=hidevlab-npu bash scripts/hidevlab/agent_connect.sh --exec \
  'cd /workspace/ascendc && source scripts/ascend950/use-cann91.sh && \
   SKIP_BUILD=1 FULLCHIP_CUBE_N=28 bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh'
# 等价 lean：… run-perf-lean-950pr.sh dsa-cube-sv
```

## 产物

- 远端：`/workspace/user_data/mldsa_cube_sv_remeasure_950_20261111T111507Z/`
- 计划索引：[`INDEX.md`](INDEX.md)
