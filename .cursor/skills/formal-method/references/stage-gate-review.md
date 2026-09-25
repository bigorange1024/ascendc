# 阶段门禁评估（Stage-Gate Review）

> 用户提案（2026-09-25）：主 Agent **声称阶段完成**后，必须另起 **独立 subagent** 评估；**PASS 才可请用户验收**，FAIL 则按意见改完再评。  
> 本文件是 formal-method 的硬流程；与 \(\Gamma\) 用户确认 **正交**（评估 ≠ 升 certified）。

---

## 1. 目标

| 要防的 | 做法 |
|--------|------|
| 主 Agent 自我表扬、漏记、越界写码 | 换一个 **无主对话偏见** 的 subagent 按清单审 |
| 「绿了就完工」 | 评估看 **管理+门禁+证据**，不只看单次 PASS 日志 |
| 用户被迫当唯一质检 | 用户只看评估结论 + 主 Agent 是否已按 FAIL 整改 |

---

## 2. 何时触发（强制）

主 Agent 在回复中即将声称以下任一「阶段完成」时，**先**跑评估，**再**写「可验收」：

| 阶段标签 | 典型声称 |
|----------|----------|
| `Expand` | CT 初稿齐、candidate 入库齐 |
| `Probe` | 队首 Missing 的探针/共享库证据齐、`tests_ok` 已写 |
| `Certify-prep` | PENDING 话术与证据齐，**请你确认**之前 |
| `Write-prep` | GRANTED 后、customspec/目录就绪，即将写 `examples/` |
| `Archive` | CT archived / 实验收工 |

**不触发**：纯问答、只改 Skill 文案且用户未要阶段验收、用户显式说「跳过阶段评估」或 `/no-stage-gate`。

---

## 3. 角色分工

| 角色 | 做什么 | 禁止 |
|------|--------|------|
| **主 Agent** | 执行 Next；声称完成前调用评估；FAIL 则只改评估指出的项 | 自己给自己写 PASS；未 PASS 就请用户「验收通过」 |
| **评估 subagent** | 只读（或只跑已有 `run.sh`/`cg_validate`）；出 verdict | 替主 Agent 继续实现新能力；擅自升 \(\Gamma\)；commit |
| **用户** | 看 PASS 报告后决定验收 / 确认 certified / 收窄 T | 被要求在 FAIL 时仍点验收 |

评估 subagent 推荐：`Task` + `subagent_type=generalPurpose`（本环境无 `code-reviewer`；亦可用 `bugbot` / `security-review` 作只读审）。`model` 默认 `inherit`。  
提示词必须 **自包含**（subagent 看不到主对话）。

---

## 4. 主 Agent 调用协议

```text
1. 写「阶段完成声明草稿」（内部）：stage=…  CT=…  本轮产物路径列表  声称的 next
2. Task(评估) ← 粘贴下方「评估提示词模板」+ 路径列表
3. 解析返回 YAML/表：verdict=PASS|FAIL
4. FAIL → 按 findings 修改 → 回到 1（同一 stage；最多 N=3 轮，仍 FAIL 则 Stop 上报用户）
5. PASS → 回写 CT.stage_review + 落盘评估记录 → 才允许对用户说「本阶段可验收」
```

CT 增补字段（可选但推荐）：

```yaml
stage_review:
  stage: Probe          # Expand|Probe|Certify-prep|Write-prep|Archive
  verdict: PASS         # PASS|FAIL|pending
  review_path: docs/specs/closure-tables/reviews/T-…-Probe-20260925.md
  reviewed_at: '2026-09-25'
```

---

## 5. 评估提示词模板（给 subagent）

```text
你是 formal-method 阶段门禁评估员（只评估、不继续实现）。
仓库根：<REPO>
阶段：<Expand|Probe|…>
CT：<path>
主 Agent 声称完成的产物路径：
- …
主 Agent 声称的 next_action / permit / |M|：…

必读：
- .cursor/skills/formal-method/references/artifact-ledger.md
- .cursor/skills/formal-method/references/stage-gate-review.md（本文件）
- 上述 CT 全文
- 相关 graph.yaml 节点（若涉及）

检查维度（逐条 PASS/FAIL + 证据路径）：
G1 门禁：动作是否越界（DENIED 时是否改了 examples/；是否只动 fill_whitelist）
G2 台账：CT 是否回写；INDEX/PENDING/evidence 是否齐全；cg_validate 是否应跑且绿
G3 产物落点：是否符合 artifact-ledger；有无静默删除/错目录
G4 证据：tests_ok 是否有可复现命令；声称 PASS 是否抽查可跑
G5 诚实：是否把 candidate 写成已入 Γ；是否把 Host 探针夸成设备全链
G6 下一步：CT.next_action 是否与 Missing 一致

输出（严格）：
## Verdict: PASS|FAIL
## Findings
- [G#] SEV={blocker|major|minor} …
## Required fixes（FAIL 时有序列表；PASS 可空）
## Notes（给用户的一句话）

blocker/major → 必须 FAIL；仅 minor 且 ≤2 条可以 PASS（须列出）。
不要修改仓库文件；不要 commit。
```

---

## 6. 评估记录落盘

| 项 | 路径 |
|----|------|
| 单次评估 | `docs/specs/closure-tables/reviews/<T-id>-<stage>-<YYYYMMDD>.md` |
| 索引 | `docs/specs/closure-tables/reviews/INDEX.md` |
| CT 指针 | `stage_review.review_path` |

记录至少含：verdict、subagent 摘要、主 Agent 整改轮次、复验结果。

处置：随 CT archived 一并保留；勿删 FAIL 记录（审计用）。

---

## 7. 与用户验收、与 \(\Gamma\) 确认的关系

```text
阶段评估 PASS  ──→  才可请用户「本阶段验收」
用户阶段验收   ──→  不等于 certified（仍要 PENDING 话术）
用户确认 certified ──→  才改 graph.yaml γ
```

三者任一失败都不得宣称「方法论闭环完成」。

---

## 8. 失败与升级

| 情况 | 处理 |
|------|------|
| 评估 FAIL | 主 Agent 按 Required fixes 改；禁止争辩式跳过 |
| 连续 3 轮 FAIL | `next_action=Stop`；把 findings 原文交给用户 |
| 评估与主 Agent 对事实争议 | 以仓库文件 + 可跑命令为准；必要时用户裁决 |
| 无 Task/subagent 可用 | CT.`warn` 记 `stage_gate_unavailable`；**不得**假装 PASS；请用户人工按 G1–G6 抽查或授权跳过 |
