# T-MLDSA-87-SIGN · 实验自动驾驶协议（实现 ↔ 验收 subagent）

**日期**：2026-09-28  
**CT**：[`docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml`](../specs/closure-tables/T-MLDSA-87-SIGN.yaml)  
**Skill 源**：[`stage-gate-review.md`](../../.cursor/skills/formal-method/references/stage-gate-review.md) · formal-method 自动机  
**目的**：用 **独立验收 subagent** 卡住「主 Agent 自我表扬」，并自动给出 **下一刀实验建议**，在 whitelist 内把 S1→S5 跑完。

---

## 1. 能自动化什么 / 不能什么

| 可自动（本协议） | 必须人（硬门禁） |
|------------------|------------------|
| Probe 实现 → 跑测 → stage-gate 评估 → 回写 CT/`tests_ok` → 选下一 `minimal_fill_head` | 升 \(\Gamma\)（`确认 certified`） |
| FAIL≤3 轮整改再评 | 授权写 `examples/`、开 Verify 新 CT |
| 连续推进到 \(M_{\mathrm{probe}}=\emptyset\) | NPU 真机窗口 / push |
| 收工时生成 PENDING 话术 | `/no-stage-gate` 或 3×FAIL 后的裁决 |

**不假装**：评估 PASS ≠ 用户验收 ≠ certified。

---

## 2. 三角色

| 角色 | 谁 | 职责 | 禁令 |
|------|-----|------|------|
| **主控 (Pilot)** | 当前主 Agent | 读 CT；派实现；调验收；按 verdict 改 CT.`next`/`minimal_fill_head`；推进阶段 | 自己给自己 PASS；越 whitelist；擅自 push / 升 Γ |
| **实现 (Builder)** | 主控自写 **或** Task 编码 subagent | 只实现 **当前队首** 一个 id；跑 `run.sh`；更新 evidence | 顺手做下一个 Missing；改 `examples/`；commit 除非主控收回 |
| **验收 (Reviewer)** | **独立** Task subagent | 只读 + 可复跑已有测试；G1–G6；输出 Verdict + **下一步建议** | 继续实现；改仓库；commit |

同时只跑 **1 个 Builder**；验收与实现 **不得**同一对话上下文当「自评」。

---

## 3. 单刀状态机（自动驾驶内核）

```text
LOOP:
  head ← CT.minimal_fill_head          # 若 M_probe=∅ → goto FINISH_PREP
  BUILD(head)                          # 实现 + 跑测
  REVIEW(stage=Probe, head)            # 独立 subagent
  if FAIL:
      fix ← Required fixes
      retries++
      if retries>3: CT.next=Stop; HALT(user)
      BUILD fixes; goto REVIEW
  # PASS
  graph[head].tests_ok=true + evidence
  PENDING 登记（不催升 Γ）
  落盘 reviews/T-MLDSA-87-SIGN-Probe-<id>-<date>.md
  CT.stage_review ← PASS
  head' ← next_in_plan(M_probe)        # 见 §4
  CT.minimal_fill_head ← head'
  CT.next_action ← Probe | Certify-prep
  retries ← 0
  continue

FINISH_PREP:
  REVIEW(stage=Certify-prep)
  if PASS → 请用户追溯升 Γ；Stop 等人
```

阶段与实验 S1–S5 对齐：见 [`F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md`](F204-ML-DSA-87-Sign_internal-aiv-ntt实现方案.md)。

---

## 4. 队首推进表（验收通过后的「下一步建议」权威源）

Reviewer **必须**按此表给 `recommended_next`（禁止跳号，除非 CT.warn 明示 defer）：

| 刚绿的 id | 建议下一 `minimal_fill_head` | 阶段 |
|-----------|------------------------------|------|
| （开局） | `C-DSA-ROUNDING` | S1 |
| `C-DSA-ROUNDING` | `C-DSA-PACK-SIG` | S1 |
| `C-DSA-PACK-SIG` | `C-DSA-EXPAND-MASK` | S1 |
| `C-DSA-EXPAND-MASK` | `C-DSA-SAMPLE-IN-BALL` | S1 |
| `C-DSA-SAMPLE-IN-BALL` | `C-DSA-EXPAND-A` | S1 |
| `C-DSA-EXPAND-A` | `C-DSA87-SIGN-INTERNAL`（Host） | S2 |
| Host Sign 证据齐 | 同 id · Device 标量 | S3 |
| Device 标量齐 | 同 id · 嵌 aiv-ntt | S4 |
| S4 齐 / \(M_{\mathrm{probe}}=\emptyset\) | `Certify-prep`（批量升 Γ 话术） | S5 |

若 Reviewer 发现队首与表不一致 → **FAIL [G6]**。

---

## 5. 过审标准 + 验收提示词（Sign 专用）

### 5.1 PASS 硬条件（缺任一条 = FAIL）

```text
P1 复跑：bash <probe>/run.sh 退出码 0，且 STATUS.md 为 host: PASS（非 pending）
P2 台账：graph.yaml 该 id tests_ok=true，evidence 含 shared/ + probe/ 真实路径
P3 CT：missing_probe 已去掉本 id；minimal_fill_head == §4 推进表下一 id；
      stage_review.review_path 指向本刀 reviews 文件
P4 INDEX：library/shared、ascendc-tests、closure-tables、reviews、PENDING_CERT 均已登记
P5 边界：未改 examples/；未 Alg.2 上核；未偷做队首外 Missing（禁提前绿 SIGN-INTERNAL）
P6 recommended_next 必须等于 §4 下一格

仅跑测绿但 P2–P4 未写 → 必须 FAIL（ROUNDING/PACK-SIG r1 模式）。
blocker/major → FAIL；仅 minor≤2 可 PASS（须列出）。
```

### 5.2 提示词模板

```text
你是 formal-method 阶段门禁评估员（只评估、不实现、不 commit）。
仓库根：/workspace
阶段：Probe · 队首：<HEAD>
CT：docs/specs/closure-tables/T-MLDSA-87-SIGN.yaml
协议：docs/notes/F204-ML-DSA-87-Sign-自动驾驶协议.md §5.1 过审标准强制执行
产物：<paths>
请复跑 run.sh；按 P1–P6 + G1–G8 逐条 PASS/FAIL。

## Verdict: PASS|FAIL
## Findings
## Required fixes
## recommended_next
capability: …
rationale: …
## Notes
```

---

## 6. 主控每刀对外汇报模板

```text
【SIGN-AUTO】head=<id>  build=<done|wip>  review=<PASS|FAIL|pending>  retries=k
M_probe 剩余：[…]
recommended_next=<…>
CT 已回写：是/否  review_path=…
本轮不升 Γ；未授权不 push。
```

---

## 7. 启动方式

用户一句即可开环，例如：

- `按 SIGN 自动驾驶协议推进`  
- `从 C-DSA-ROUNDING 开始自动 Probe+验收`

主控则：Builder 做队首 → Reviewer Task → 回写 → 自动下一刀，直到：

1. \(M_{\mathrm{probe}}=\emptyset\)（停在 Certify-prep 等人），或  
2. 3×FAIL / Stop，或  
3. 用户 `/pause-sign-auto` / `/no-stage-gate`。

---

## 8. 与「全流程」的诚实边界

```text
S1–S4 Probe 链     ← 本协议可无人值守推进（CPU/SIM）
S5 升 Γ            ← 必须你确认
S6 examples/Verify ← 新门禁；默认不自动开
NPU 满核/性能      ← 另排期；不进本自动环
```

若本环境 **Task/subagent 不可用**：CT.`warn` 记 `stage_gate_unavailable`；**不得**假装 Reviewer PASS；改为主控自检 G1–G6 并请你抽查，或你授权 `/no-stage-gate`。
