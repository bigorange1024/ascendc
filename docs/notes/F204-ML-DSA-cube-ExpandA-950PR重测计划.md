# F204 · ML-DSA Cube Sign/Verify · ExpandA 后 Ascend950PR 重测计划

**日期**：2026-11-11  
**原因**：`probe-stable-ops-950` Cube Sign/Verify 已改为设备 ExpandA；旧 [`PERF-950PR-probe-stable-ops-lean.md`](../../ascend950-tests/PERF-950PR-probe-stable-ops-lean.md) §3/§4 Cube Sign/Verify 数字在 Host-Â 捷径下采集，**作废待刷**。  
**机**：HiDevLab **950PR**（`hidevlab-950`），非 CANNLab 910B3。

## 范围

| 含 | 不含 |
|----|------|
| Cube **Sign/Verify** 44/65/87 · reject 正确性 | AIV / KeyGen / shard |
| lean ΣTD：MI=1 + 满核 **N=28**（950 真 AIC 数） | 旧表 N=20 欠填核 |
| 旁注 T_io | 批处理 ops/s 混表 |

## 入口

```bash
# 干跑（本机无卡）
bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh --check-paths

# HiDevLab 开机后（Cursor）
HIDEVLAB_HOST=hidevlab-950 bash scripts/hidevlab/agent_connect.sh
bash scripts/hidevlab/sync_paths.sh \
  ascend950-tests/probe-stable-ops-950/ml-dsa \
  ascend950-tests/probe-stable-ops-950/scripts \
  scripts/ascend950
bash scripts/hidevlab/agent_connect.sh --exec \
  'cd /workspace/ascendc && source scripts/ascend950/use-cann91.sh && \
   SKIP_BUILD=0 bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh'
```

或卡上直接：
```bash
cd /workspace/ascendc && source scripts/ascend950/use-cann91.sh
SKIP_BUILD=0 bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh
# 等价 lean：SKIP_BUILD=0 bash ascend950-tests/probe-stable-ops-950/scripts/run-perf-lean-950pr.sh dsa-cube-sv
```

## 写回

1. `PERF-950PR-probe-stable-ops-lean.md` §3 Cube Sign/Verify（N=1）  
2. §4 Cube Sign/Verify（改标 **N=28**，替换旧 N=20 行）  
3. stamp + tip；**勿**改 AIV/KeyGen

## 预期

设备 ExpandA 计入墙后 Cube SV ΣTD 升高；相对 AIV 可能全面变慢（与 910B3 同叙事）。正确性须 PASS。
