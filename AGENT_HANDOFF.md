# AGENT_HANDOFF

**日期**：2026-09-29  
**分支**：`main`（本轮 push：Verify SIM 矩阵收束 · 默认 E2 fuse）

---

## ★ 明日上机（P0 · Verify V4）

探针：`ascendc-tests/probe-f204-aiv-ntt-verify-device/`  
默认路径：`VERIFY_NTT=aiv` · `VERIFY_EXP=baseline`（Gather + UseHint fuse）  
SIM 最优 tick **5061929**；CT `T-MLDSA-87-VERIFY` **Stop**（NPU 另授 → 本批上机）。

```bash
# Cursor 侧同步到 CANNLab（禁在卡上 git pull）：
bash scripts/cannlab/sync_repo_via_bundle.sh

# 真机（例 Ascend910B3；按卡改 -v）：
cd ascendc-tests/probe-f204-aiv-ntt-verify-device
VERIFY_EXP=baseline bash run.sh -r npu -v Ascend910B3          # accept tc169
VERIFY_TC=reject VERIFY_EXP=baseline bash run.sh -r npu -v Ascend910B3
# 性能：沿用 DSA lean ΣTD / msprof 口径（禁用 SIM tick 冒充 NPU µs）
```

验收：ACVP accept+reject 绿 + 记 ΣTD µs；回写 STATUS / qa；不升 Γ。

---

## ★ 可选同机会话（已有脚本）

```bash
bash scripts/cannlab/sync_then_run_from_agent.sh
# 默认仍含 KeyGen+Sign Wire V2 复测 + KEM 满核；与 Verify V4 可分开跑
```

| Phase | 内容 |
|-------|------|
| Verify V4 | ML-DSA-87 Verify_internal Device NPU（本批 P0） |
| （可选） | KeyGen/Sign Wire V2 NPU 复测 · KEM 满核 |

---

## ★ Verify SIM 矩阵结论（已入库）

| 判决 | 项 |
|------|-----|
| **ADOPT 默认** | E2 fuse · tick **5061929** |
| REJECT | pw_v2b/v2a · pack_w1 · chknorm · ExpandA pre |
| 文档 | `docs/notes/F204-ML-DSA-87-Verify_internal-单核优化SIM矩阵.md` |

---

## ★ 纪律

- CANNLab：**禁 `git pull`**，用 `sync_repo_via_bundle.sh`
- 测完禁 `agent_link_keepalive`
- 不升 Γ / incubating / stable（除非另令）
