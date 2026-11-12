# F204 · ML-DSA Cube Sign/Verify · ExpandA 后 910B3 重测计划

**日期**：2026-11-11  
**状态**：**DONE** · stamp `mldsa_cube_sv_remeasure_20261111T052734Z` · reject 3/3 + lean **12/12 PASS**  
**原因**：stable cube Sign/Verify 已改为 **设备 ExpandA**，禁止 Host `A_expand.bin`。旧 Host-Â 捷径数字已作废并刷表。  
**选型后记**：单用例主看 AIV；Cube 作对照 → [`qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](../../qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)。

## 范围

| 含 | 不含 |
|----|------|
| Cube **Sign** 44/65/87 · N=1 + N=20 | AIV 路线（未改） |
| Cube **Verify** 44/65/87 · accept+reject 正确性；N=1+20 性能 | Cube **KeyGen**（本波未改 Host-Â） |
| 主口径 **ΣTD**；T_io 旁注 | 950PR NPU（另轨） |

## 入口

```bash
# 干跑（本机无卡也可）
bash scripts/cannlab/mldsa_cube_sign_verify_remeasure_910b3.sh --check-paths

# CANNLab 开机后（Cursor 侧）
bash scripts/cannlab/sync_then_run_from_agent.sh dsa-cube-sv
```

产物：`/mnt/workspace/mldsa_cube_sv_remeasure_<stamp>/`（`results.tsv` + `SUMMARY.md`）。

## 写回

1. `qa/pqc_operators_perf_910B3.md` §5 Cube Sign/Verify 列、§6 Cube Sign/Verify 行  
2. `qa/pqc_operators_perf_by_route.md` §4  
3. stamp tip + OUT_ROOT；**勿**改 AIV / KeyGen Cube 栏

## 预期

设备 ExpandA 计入墙后，Cube Sign/Verify ΣTD **相对旧 Host-Â 表升高属正常**；正确性须 PASS。

## 结果（2026-11-11 · DONE）

- **OUT**：`/mnt/workspace/mldsa_cube_sv_remeasure_20261111T052734Z`
- **正确性**：reject 3/3 + Sign/Verify N=1/20 = **12/12 PASS**
- **写回**：`qa/pqc_operators_perf_910B3.md` §5/§6 · `qa/pqc_operators_perf_by_route.md` §4 · TSV [`qa/2026-11/2026-11-11-mldsa-cube-sv-expanda-910B3-results.tsv`](../qa/2026-11/2026-11-11-mldsa-cube-sv-expanda-910B3-results.tsv)
- **机时**：测完 **不用了**（禁 keepalive）
