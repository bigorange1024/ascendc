# AGENT_HANDOFF

**日期**：2026-11-03  
**分支**：批处理注释/format → `cursor/950pr-align-compare-suite-all`（PR [#33](https://github.com/bigorange1024/ascendc/pull/33)，HEAD `8bfc6ef2`）；交付主线仍认 **`main`**。  
**机时**：HiDevLab **950PR**（READY 名 `hidevlab-npu` · IP `100.107.12.124` · Ascend950PR · CANN 9.1）本轮已用于重编+正确性；**可关机**（无 keepalive）。

## ★ 锁定决策（仍有效 · 2026-11-02）· ML-DSA stable 多核单用例目录

| 项 | 钉死内容 |
|----|----------|
| **范围** | **仅 ML-DSA**（44/65/87）；**ML-KEM 不做** stable 多核单用例目录 |
| **布局** | 每参数组 sibling **`aiv-ntt-shard/`**（非 SLH 同目录双模） |
| **叶子** | `stable-…-{keygen-…-row-shard,sign-…-a-shard,verify-…-a-shard}` |
| **状态** | 9 树 + by-route **§7** 数字已在 `main`；交叉链补 `_910B3` / `aiv-ntt-shard/INDEX` |
| **脚本** | `SHARD_TREE=stable`（默认）· `incubating` 对照；`scripts/cannlab/sync_then_run_from_agent.sh dsa-shard` |
| **纪要** | [`qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md`](qa/2026-11/2026-11-02-MLDSA-stable多核单用例目录决策.md) |

**表 7 主栏 `T_pipe`@16（µs · 910B3）**：KG 978/994/1094 · Sign 2873/2151/2682 · Ver 1329/1679/2045。  
产物：`/opt/cursor/artifacts/mldsa_stable_aiv_ntt_shard_910b3_20261102T062402Z/`  

## ★ 现行真相

- **隔离**：950 ↔ 910 **勿混**。950 在 [`ascend950-tests/`](ascend950-tests/INDEX.md)。  
- **CANNLab 910B3**：stable `aiv-ntt-shard` **18/18** → by-route **§7**（DSA 分片唯一交付栏）。  
- **HiDevLab 950PR**（本轮 2026-11-03）：  
  - 批处理树：**中文注释 + format**；修 `clang-format SortIncludes` 打乱 `mlkem_fast_operators`/`vdot_operators` 顺序（`.clang-format` → `SortIncludes: Never`）。  
  - 重编 encaps/decaps/sign/verify/keygen 设备 `.so` 成功；叠加重编库正确性 **18/18 PASS**（KEM×3×3 + DSA×3×3 · B=8）。  
  - 既有 suite-all **144/144** / 正确性 **36/36**（2026-11-02）仍有效；COMPARE Product 对齐在 PR #33。  
  - **禁止**把 950 数填进 by-route 910 表。  
- 仓级打开项真源：[`qa/TODO.md`](qa/TODO.md)（勿用 Agent 会话 TODO 冒充）。  
- 本日纪要：[`qa/2026-11/2026-11-03-950批处理注释format与整仓TODO刷新.md`](qa/2026-11/2026-11-03-950批处理注释format与整仓TODO刷新.md)。

## ★ 下一刀（整仓 · 来自 qa/TODO）

| 优先级 | ID | 状态 |
|--------|-----|------|
| P1 | **T-pipeline** | 打开 · 待研究（无设计前不上机） |
| P1 | **T-colleague-brief** | 待定（做时连带 **T-f205-impl-doc**） |
| P2 | **T-f205-impl-doc** / **T-f203-204-reuse-f205** | 文档债（实现侧已告一段落） |
| P2 | **T-mldsa-stable-shard-dirs** | 有条件关闭 · 建议补 9 树 CPU+SIM |
| 工程 | PR [#33](https://github.com/bigorange1024/ascendc/pull/33) | merge 后可删会话分支 |

**暂缓 / 空**；无待拍板行。950 机时无强制占用。
