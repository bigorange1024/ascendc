# cannbot-skills 挂钩

## 原则

- **不** vendor 进 `.cursor/skills/`（保持既有纪律）。  
- CT / CG 可登记 `tool-cannbot`；执行时只读 `thirdparty/cannbot-skills/ops/...`。  
- 路径缺失：`cannbot.status=skipped_missing_thirdparty`，写入 CT `warn`；**不得**假装已跑审计。

## 建议触发点（Probe / Write 前）

| 时机 | 建议 op（名称以 thirdparty 实际为准） | 目的 |
|------|--------------------------------------|------|
| 改跨核握手 / SoftSync / flag | `ascendc-sync-audit`（若存在） | 防卡死回归 |
| 写 AscendC API 用法拿不准 | `ascendc-api-best-practices` | 减 API 误用 |
| 杀挂 / 核心转储 | `ascendc-crash-debug` | 排障 |

绑定背景：`docs/history/plans/2026-09-07-Encrypt-cannbot直调开发绑定.md`。

## 与 Γ

cannbot 本身通常是 **工具能力**，不等于算法积木已获证；跑过 audit ≠ \(\mathrm{Missing}=\emptyset\)。
