# AGENT_HANDOFF

**日期**：2026-10-05  
**分支**：`main` @ `492604f1`（已与 `origin/main` 同步；**禁分叉**）  
**机时**：**不用了**（国庆远程下电；真机对照 **≥2026-10-08** 再开）

## ★ 冻结结论（用户 2026-10-05）

- **无实机前不定性能优劣**；SIM tick 对照仅作参考，禁止外推 NPU µs。
- **正确性**：aiv-ntt 与 cube-ntt 两路 ML-DSA（KeyGen/Sign/Verify · 44/65/87）在 **CPU+SIM ACVP** 上均已绿 → **先保持现状**，等假期结束服务器上线再采 NPU。
- Γ / `examples/` Write：**未**升 · **DENIED**；话术与矩阵计划已备，不催。

## 双路线 SIM 状态（保持）

| 路线 | KeyGen | Sign | Verify |
|------|--------|------|--------|
| **aiv-ntt** | 44/65/87 device SIM PASS（87 另有历史 NPU 点） | 44/65/87 SIM PASS | 44/65/87 accept+reject SIM PASS |
| **cube-ntt** | 44/65/87 CPU+SIM ACVP PASS | 44/65/87 CPU+SIM ACVP PASS | 44/65/87 accept+reject CPU+SIM PASS |

CT：`T-MLDSA-CUBE-{KEYGEN,SIGN,VERIFY}-WAVE` 均 **Stop** · Reviewer PASS；aiv 多参数组队列此前已 Stop。

## 假期后首刀（≥10/8）

1. bundle sync（禁 CANNLab `git pull`）
2. 开 cube `ASCENDC_CASE_SUPPORTS_NPU`（现为 0）
3. 按 `docs/notes/F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md` 同向量采 `task_duration`
4. 干跑预检：`bash scripts/cannlab/dsa_cube_npu_matrix_dryrun.sh --check-paths`
5. 测完禁 keepalive；再谈路线取舍 / 升 Γ

## 证据入口

- 对照：`docs/notes/F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md`
- cube Verify/Sign artifacts：`/opt/cursor/artifacts/cube-verify-*` · `sign{44,65,87}_*_acvp_pass.log`
- 各 `ascendc-tests/probe-f204-{aiv-ntt,cube}-*-device*/STATUS.md`
