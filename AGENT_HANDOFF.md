# AGENT_HANDOFF

**日期**：2026-10-05  
**分支**：`main`（用户授权 push；**禁分叉**）  
**机时**：远程 NPU **国庆下电**；真机对照 **≥2026-10-08** 再开

## ★ 当前真相

- cube-ntt 战役 **KeyGen → Sign → Verify**（44/65/87）探针 **CPU+SIM ACVP 全绿**
- CT：
  - `T-MLDSA-CUBE-KEYGEN-WAVE` · Stop（Reviewer PASS 2026-10-03）
  - `T-MLDSA-CUBE-SIGN-WAVE` · Stop（台账对齐；Sign 独立门禁未另复评 · Verify 评审 minor 披露）
  - `T-MLDSA-CUBE-VERIFY-WAVE` · Stop（Reviewer PASS 2026-10-05 · `reviews/T-MLDSA-CUBE-VERIFY-WAVE-Probe-2026-10-05.md`）
- Verify ticks（accept / reject）：
  - 44：**2106910** / **2329598**
  - 65：**2897088** / **2530317**
  - 87：**3548417** / **3488891**
- 图谱：`C-DSA*-{KEYGEN,SIGN,VERIFY}-CUBE` 均 `tests_ok=true` · `candidate` · Γ **未**升（retrospective）
- 对照笔记：`docs/notes/F204-ML-DSA-cube-vs-aiv-SIM-tick对照.md`
- 战役 RG：`docs/rg-mldsa-cube-verify.yaml` + `.viz.html`（`rg_validate` OK）

## 下一刀（停机窗口可做 / 不可做）

| 可做（无 NPU） | 暂缓 |
|----------------|------|
| 文档/图谱/RG 收口；qa 负结果归档 | NPU `task_duration` / 满核 |
| SIM 复跑 / 诊断；知识库 | `examples/` incubating（DENIED） |
| 升 Γ 话术准备（PENDING_CERT 已列） | 擅自 `certified` |
| 规划 10/8+ 真机矩阵（cube vs aiv 同向量） | CANNLab 空转 keepalive |
| Sign 波独立 Methodology Reviewer（可选补档） | |

## 证据

- `/opt/cursor/artifacts/cube-verify-{44,65,87}-{cpu,sim}-{accept,reject}.log`
- 各 `probe-f204-cube-*-device-*/STATUS.md`
