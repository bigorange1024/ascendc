# AGENT_HANDOFF

**日期**：2026-11-12  
**分支 / tip**：**`main`** @ `48723271`  
**当日刀**：刷新 KB/图谱 + 合入 ExpandA/AIV-first + mc950 真满核 → **已推 main**；清理 feature 分支。

## ★ 今日落地

| 项 | 状态 |
|----|------|
| ML-DSA 单用例选型 | **钉**：单 AIV 主 → shard 辅 → Cube 对照（910=950） |
| KB | `K-910-OP-DSA-AIV-FIRST` / `K-950-OP-DSA-AIV-FIRST` |
| RG | DSA `D-DSA-AIV-FIRST` + ExpandA 事实节点；viz 已刷 |
| PERF-950 | mc950 N=56/28 + ExpandA Cube SV 覆盖写回 |
| 分支清理 | 删除 `cursor/rg-opt-tech-per-op-910-950`、`cursor/950pr-mc950-fullchip-remeasure`；PR #34/#35 closed |

纪要：[`qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md`](qa/2026-11/2026-11-12-MLDSA-单用例主看AIV-Cube对照.md)

## ★ 工程遗留

| 优先级 | ID | 状态 |
|--------|-----|------|
| P1 | **T-stable-on-950** | 评估已落；R0 适配 / R1 RegTensor 另开 |
| P1 | **T-f204-opt-docs** | 打开；叙事默认跟 AIV |

## ★ 机时

文档阶段可关机；无新上机需求。
