# AGENT_HANDOFF

**日期**：2026-10-05  
**分支**：`main`（用户授权 push；**禁分叉**）  
**机时**：远程 NPU **国庆下电**；真机对照 **≥2026-10-08** 再开 · **不用了**

## ★ 当前真相

- cube-ntt 战役 **KeyGen → Sign → Verify**（44/65/87）探针 **CPU+SIM ACVP 全绿**
- CT（三波均 Stop · Reviewer PASS）：
  - `T-MLDSA-CUBE-KEYGEN-WAVE` · 2026-10-03
  - `T-MLDSA-CUBE-SIGN-WAVE` · 2026-10-05 **独立补档**（`reviews/T-MLDSA-CUBE-SIGN-WAVE-Probe-2026-10-05.md`）
  - `T-MLDSA-CUBE-VERIFY-WAVE` · 2026-10-05
- 图谱：`C-DSA*-{KEYGEN,SIGN,VERIFY}-CUBE` · `tests_ok=true` · `candidate` · Γ **未**升
- 升 Γ 话术已备：`PENDING_CERT.md`「2026-10-05 · cube 战役追溯升 Γ」· **等你确认**
- 真机矩阵：`docs/notes/F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md`  
  干跑：`bash scripts/cannlab/dsa_cube_npu_matrix_dryrun.sh`

## 下一刀

| 可做 | 暂缓 |
|------|------|
| 你确认后执行升 Γ（仅 cube 批次 10 id） | 擅自 `certified` |
| ≥10/8：开 cube `ASCENDC_CASE_SUPPORTS_NPU` + 跑矩阵 | 停机期 SSH/keepalive |
| | `examples/` Write（DENIED） |

## 证据

- Sign：`/opt/cursor/artifacts/sign{44,65,87}_{cpu,sim*_acvp_pass}.log`
- Verify：`/opt/cursor/artifacts/cube-verify-{44,65,87}-{cpu,sim}-{accept,reject}.log`
