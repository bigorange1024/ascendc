# 阶段门禁评估（Stage-Gate / Methodology Reviewer）

> **硬规则（2026-09-29 强化）**：凡 formal-method 管辖的**实验 / 编码 / 闭包补缺**工作流，结束前必须另起 **独立「方法论验收」subagent**，按本文件与数学/方法论工具要求核查；**仅当其 verdict=PASS** 才允许结束该阶段工作流（对用户声称完成、推进下一刀、或收工）。主 Agent **不得**自评 PASS。  
> 与 \(\Gamma\) 用户确认 **正交**（评估 ≠ 升 certified）。跳过仅当用户显式 `/no-stage-gate`。

---

## 1. 目标

| 要防的 | 做法 |
|--------|------|
| 主 Agent 自我表扬、漏记、越界写码 | 换一个 **无主对话偏见** 的 Methodology Reviewer subagent 按清单审 |
| 「绿了就完工 / 直接开下一刀」 | **未 PASS 禁止**结束本阶段工作流、禁止写「可验收」、禁止把 CT.`next` 推进到下一队首（除非 Reviewer 明确批准 defer） |
| 用户被迫当唯一质检 | 用户只看评估结论 + 主 Agent 是否已按 FAIL 整改 |

---

## 2. 何时触发（强制）

主 Agent 在以下任一情况 **之前**，必须先跑 Methodology Reviewer 且得到 **PASS**：

| 触发点 | 说明 |
|--------|------|
| **结束本阶段工作流** | 即将对用户说「本刀/本阶段做完了」、`Stop`、或切换到下一 `minimal_fill_head` |
| 声称阶段完成 | `Expand` / `Probe` / `Certify-prep` / `Write-prep` / `Archive` |
| 请用户验收 | 任何「请验收 / 可点确认」话术 |

| 阶段标签 | 典型声称 |
|----------|----------|
| `Expand` | CT 初稿齐、candidate 入库齐 |
| `Probe` | 队首 Missing 的探针/共享库证据齐、`tests_ok` 已写或部分证据齐（如 Host 齐 Device 未齐也算一刀收束） |
| `Certify-prep` | PENDING 话术与证据齐，**请你确认**之前 |
| `Write-prep` | GRANTED 后、customspec/目录就绪，即将写 `examples/` |
| `Archive` | CT archived / 实验收工 |

**不触发**：纯问答、只改 Skill 文案且用户未要阶段验收、用户显式 `/no-stage-gate`。

**禁止的结束姿势**（无 Reviewer PASS 时）：

- 「Host 已 PASS，下一步直接开 Device」却不经 Reviewer  
- 把 `tests_ok` 改 true / 清空 `missing_probe` 后直接宣称收工  
- commit/push「阶段完成」类文档却跳过评估（commit/push 另受 `AGENTS.md` 约束）

---

## 3. 角色分工

| 角色 | 做什么 | 禁止 |
|------|--------|------|
| **主 Agent** | 执行 Next；**结束本刀前**调用 Methodology Reviewer；FAIL 则只改评估指出的项 | 自己给自己写 PASS；未 PASS 就结束工作流 / 请用户验收 |
| **Methodology Reviewer（评估 subagent）** | 按 formal-method + 数学工具要求只读核查（可复跑已有 `run.sh` / `rg_validate`）；出 verdict | 替主 Agent 继续实现新能力；擅自升 \(\Gamma\)；commit；无依据放行 |
| **用户** | 看 PASS 报告后决定验收 / 确认 certified / 收窄 T | 被要求在 FAIL 时仍点验收 |

评估 subagent：`Task` + 独立上下文（推荐 `generalPurpose` / `explore` 只读）。`model` 默认 `inherit`。  
提示词必须 **自包含**（subagent 看不到主对话）。  
提示词须写明身份：**「formal-method 方法论验收员（Methodology Reviewer）」**。

---

## 4. 主 Agent 调用协议

```text
1. 写「阶段完成声明草稿」（内部）：stage=…  CT=…  本轮产物路径列表  声称的 next
2. Task(Methodology Reviewer) ← 粘贴下方「评估提示词模板」+ 路径列表
3. 解析返回：verdict=PASS|FAIL
4. FAIL → 按 findings 修改 → 回到 1（同一 stage；最多 N=3 轮，仍 FAIL 则 Stop 上报用户）
5. PASS → 落盘 docs/specs/closure-tables/reviews/ + 回写 CT.stage_review
6. **仅此时**允许：对用户说「本阶段可验收」/ 结束本刀工作流 / 按 Reviewer.recommended_next 推进队首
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

## 5. 评估提示词模板（给 Methodology Reviewer subagent）

```text
你是 formal-method **方法论验收员**（Methodology Reviewer）：只评估、不继续实现。
依据：formal-method Skill、闭包表 CT、能力图谱、数学/方法论工具（rg_validate 等）与证据路径真实性。
仓库根：<REPO>
阶段：<Expand|Probe|…>
CT：<path>
主 Agent 声称完成的产物路径：
- …
主 Agent 声称的 next_action / permit / |M| / minimal_fill_head：…

必读：
- .cursor/skills/formal-method/SKILL.md
- .cursor/skills/formal-method/references/stage-gate-review.md（本文件）
- .cursor/skills/formal-method/references/closure-table.md
- 上述 CT yaml
- 相关 graph.yaml 节点与 notes（若声称涉及）

核查维度（G1–G8，缺一可 FAIL）：
G1 CT 与声称一致：goal/route/missing/missing_probe/next/permit/whitelist
G2 未越界：未改 examples/（除非 GRANTED+customspec）；未擅自升 gamma
G3 Dep*/Forbidden：无脑补 id；ForbiddenHit 空或已披露
G4 证据真实：STATUS/run 日志/产物路径存在；可复跑则抽查 run.sh 或关键命令
G5 数学/方法论工具：涉及 RG 时 rg_validate 应可通过；SIM≠NPU；禁止假绿口径
G6 tests_ok / M_probe 与事实匹配（Host-only 绿不得把顶层 tests_ok 偷写成 true，除非 CT 明示）
G7 命题边界：未把未点名算子/incubating/stable/升 Γ 塞进本刀
G8 下一步建议：recommended_next 是否合法（同 CT 队首或显式 Stop）

输出格式（严格）：
verdict: PASS|FAIL
findings:
  - severity: blocker|major|minor
    id: G…
    detail: …
required_fixes:   # FAIL 时必填
  - …
recommended_next: <capability-id|Stop|Defer:…>
summary: <≤5 行>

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
Methodology Reviewer PASS  ──→  才可结束本阶段工作流 / 请用户「本阶段验收」
用户阶段验收               ──→  不等于 certified（仍要 PENDING 话术）
用户确认 certified         ──→  才改 graph.yaml γ
```

三者任一失败都不得宣称「方法论闭环完成」。

---

## 8. 失败与升级

| 情况 | 处理 |
|------|------|
| 评估 FAIL | 主 Agent 按 Required fixes 改；禁止争辩式跳过；**禁止**开下一刀 |
| 连续 3 轮 FAIL | `next_action=Stop`；把 findings 原文交给用户 |
| 评估与主 Agent 对事实争议 | 以仓库文件 + 可跑命令为准；必要时用户裁决 |
| 无 Task/subagent 可用 | CT.`warn` 记 `stage_gate_unavailable`；**不得**假装 PASS；请用户人工按 G1–G8 抽查或授权跳过 |
