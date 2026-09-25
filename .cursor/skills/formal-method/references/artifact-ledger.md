# formal-method 产物台账：生成什么、放哪、怎么记、怎么处置

> Agent **每轮**写/改产物前对照本表；用户盯「有没有乱放、有没有漏记、退役有没有挪」。  
> 与 CT `fill_whitelist` 冲突时：**以 CT 当轮 whitelist + 本表「禁落」列为准**。

---

## 0. 一句话

| 面 | 管什么 | 根目录 |
|----|--------|--------|
| **数据面（证书）** | 能力节点 \(G,\Gamma\)、PENDING | `docs/specs/capability-graph/` |
| **控制面（门禁）** | 任务 CT、permit、next | `docs/specs/closure-tables/` |
| **规格面（参数/契约）** | 参数卡、registry、探针设计笔记 | `docs/specs/*.md` · `docs/notes/` |
| **证据面（可跑绿）** | 共享库、临时探针 | `library/shared/` · `ascendc-tests/` |
| **交付面（双锁后）** | incubating/stable 算子 | `examples/`（**仅 GRANTED∧customspec**） |
| **战役面（可选）** | 推理图 yaml/viz | `docs/specs/reasoning-graphs/` · 退役→`docs/history/reasoning-graphs/` |
| **Skill 本体** | 手册（不随任务复制） | `.cursor/skills/formal-method/` |

**禁止**：把 CT / 参数卡 / candidate 证据堆进 `qa/` 当永久台账；禁止无 CT 在 `examples/` 开 ML-DSA 树。

---

## 1. 按自动机阶段：会生成什么

### 1.1 Expand（开局 / 缺积木入库）

| 产物 | 路径 | 必做记录 | 后续处置 |
|------|------|----------|----------|
| 能力节点（candidate） | `docs/specs/capability-graph/graph.yaml` | `cg_validate`；必要时改 `rg-capability-base.yaml` + 官方 `rg_viz` | 升 Γ 后仍留台账；废弃节点标 `forbidden` 或迁历史说明，**勿静默删有引用边** |
| PENDING 行 | `docs/specs/capability-graph/PENDING_CERT.md` | 写清 id / tests_ok / 请确认话术 | 用户确认后可折叠进「已升 Γ 波次摘要」；勿删历史确认段 |
| 参数卡（若跨算法） | `docs/specs/fips204-*.md` 等 | 链到 CT.`parameter_card`；`docs/specs/INDEX.md` 可加一行 | 实验草案→锁生产：改状态栏；作废→`docs/history/` 或文首「废止」+ CT 改挂 |
| CT 初稿 | `docs/specs/closure-tables/T-<id>.yaml` | 登记 `docs/specs/closure-tables/INDEX.md` | 见 §3 |
| （可选）战役 RG | `docs/specs/reasoning-graphs/rg-*.yaml` | INDEX；官方 viz | 战役结束→`docs/history/reasoning-graphs/` |

### 1.2 Probe（有界补缺 · DENIED 时唯一大胆写码区）

| 产物 | 路径 | 必做记录 | 后续处置 |
|------|------|----------|----------|
| 共享原语 | `library/shared/<name>/` | `library/shared/INDEX.md` 一行；CG `evidence` | **长期保留**（多 CT 复用）；改 API 须新 evidence / Dirty |
| Host/设备探针 | `ascendc-tests/<probe-…>/`（未双过勿用 `pass-`） | `STATUS.md` + `ascendc-tests/INDEX.md`；CG evidence | CPU+SIM 双过可改名前缀 `pass-`；路线关闭→`ascendc-tests/history/` 或 `frozen/`（见该目录 INDEX） |
| 设计/契约笔记 | `docs/notes/<主题>.md` | `docs/notes/INDEX.md` | 定稿留 notes；过时迁 `docs/history/notes/` |
| CT 回写 | 同 CT 文件 | `missing`/`tests_ok` 链、`next_action`、`updated` | 每轮必写 |
| 跑测日志（可选） | `/opt/cursor/artifacts/` 或用例内 `output/` | 汇报可链；**不**当 Γ 唯一证据 | 可删；以可复现 `run.sh` 为准 |

**Probe 禁落**：`examples/**`、无登记的仓库根临时目录、把 Kyber 树改参冒充 DSA。

### 1.3 Certify（等用户）

| 产物 | 路径 | 必做记录 | 后续处置 |
|------|------|----------|----------|
| PENDING 更新 | `PENDING_CERT.md` | 确认话术 | 确认后 Agent 改 `graph.yaml`：`certified`+`gamma`+`user_certified` |
| CT | `permit` 可能仍 DENIED（其它 Missing） | `minimal_fill_head` 指向下一 id | 全部闭合前不 Write 顶层 |

### 1.4 Write（GRANTED 之后 · 本 Skill 不单开锁）

| 产物 | 路径 | 必做记录 | 后续处置 |
|------|------|----------|----------|
| customspec | 用例目录 `*-customspec.*` | impl-spec / 用户指定 | 随用例 lifecycle |
| 算子实现 | `examples/incubating/...` | delivery / STATUS / registry | 晋级 `stable/`；否决→frozen 规则 |
| baseline-registry | `docs/specs/*-baseline-registry.md` | specs INDEX | 长期；变更须停问 |
| CT | `permit=GRANTED` 期间保持与实现同步；Dirty 则回 Probe/Certify | `updated` | 目标达成可 **归档 CT**（§3） |

---

## 2. 记录清单（Agent 每轮自检）

写完 diff 后，下列勾选（缺一项 = 管理不合格）：

```text
[ ] CT 已回写（permit / missing / next / updated / notes）
[ ] 新/改能力已在 graph.yaml；evidence.path 真实存在
[ ] tests_ok=true ⇒ PENDING_CERT 有对应行（或本轮已确认升 Γ）
[ ] 新共享库 ⇒ library/shared/INDEX.md
[ ] 新探针 ⇒ ascendc-tests/INDEX.md + STATUS.md
[ ] 新笔记/参数卡 ⇒ 对应 INDEX 或 CT 反链
[ ] 新 CT ⇒ closure-tables/INDEX.md
[ ] cg_validate 绿；若动 RG ⇒ rg_validate + 官方 rg_viz
[ ] 汇报含检查单；未授权不 commit
```

---

## 3. CT 生命周期与处置

| 状态 | 含义 | 处置 |
|------|------|------|
| **现行** | INDEX 标明「现行」；`updated` 近 | 只改这一份推进 Missing |
| **被收窄替代** | 如 `T-MLDSA-V0` → `T-MLDSA-87-KEYGEN` | 旧 CT **保留**；INDEX 注「旧壳/已被替代」；勿删，便于审计 |
| **目标达成** | \(T\) 完成且用户同意收工 | CT 文首加 `status: archived` + 日期；可迁 `docs/history/` **或** 留原位标 archived（二选一，INDEX 写明） |
| **路线作废** | 参数组/目标取消 | `status: aborted` + 原因；探针按 frozen/history 规则；Γ 节点不自动删除 |

**同一逻辑目标**不要并行两份「现行」CT；收窄时改 `goal` 或新开 `T-…` 并在 INDEX 切换现行指针。

---

## 4. 能力节点处置

| 状态 | 谁改 | 处置 |
|------|------|------|
| `candidate` tests_ok=false | Agent | 继续 Probe；evidence 可只有设计 doc |
| `candidate` tests_ok=true | Agent 列 PENDING；**用户**确认 | 确认后 → `certified` |
| `certified` | 仅用户授权的变更 | 破坏性改动 → Dirty → 相关 CT 回 DENIED |
| `forbidden`（X-NO-*） | 慎改 | 作模板引用 = ForbiddenHit |

废弃实验能力：优先 **停止新 CT 依赖** + PENDING/INDEX 注明；不要为了「干净」抹掉曾支撑证据的节点 id（断 deps 历史）。

---

## 5. 探针与共享库处置

| 类型 | 保留 | 退役 |
|------|------|------|
| `library/shared/f204_*` 等已被 Γ evidence 引用 | **保留** | API 弃用：文首 deprecated + 新库 id；旧路径暂留 |
| `ascendc-tests/probe-*` | 现行 INDEX | 闲置→`history/`；否决→`frozen/` |
| `pass-*` | 双过验收 | 同上 |
| `/opt/cursor/artifacts/*` | 汇报用 | 随时可删 |

---

## 6. 与本仓其它目录的边界

| 目录 | formal-method 是否写入 | 说明 |
|------|------------------------|------|
| `docs/specs/capability-graph/` | **是（权威台账）** | 唯一 \(\Gamma\) 源 |
| `docs/specs/closure-tables/` | **是（权威 CT）** | 一门一 CT 现行 |
| `docs/specs/reasoning-graphs/` | 可选 | 战役推理；提炼进 CG，不替代 CT |
| `docs/notes/` | Probe 契约/技术总结 | 非 CT |
| `docs/research/` | Skill 人读说明、教材 | 少放机读 CT |
| `docs/history/` | 退役 RG/笔记/计划 | 处置终点之一 |
| `qa/` | 过程讨论 | **不**替代 PENDING_CERT / CT |
| `library/shared/` | Probe 原语 | whitelist 常开 |
| `ascendc-tests/` | Probe 用例 | whitelist 常开 |
| `examples/` | **仅 Write 阶段** | 双锁 |
| `graph-tests/` | 一般 **不**由本 Skill 开 ML-DSA | 现行 ML-KEM 交付场 |
| `.cursor/skills/formal-method/` | 改 Skill 须用户当次确认 | 不把任务 CT 写进 Skill 目录 |

---

## 7. ML-DSA-87 KeyGen 实验 · 当前实物对照（2026-09-25）

| 产物 | 位置 | 处置意向 |
|------|------|----------|
| CT 现行 | `docs/specs/closure-tables/T-MLDSA-87-KEYGEN.yaml` | 实验中；收工后 archived |
| CT 旧壳 | `T-MLDSA-V0.yaml` | 保留、非现行 |
| 参数卡 | `docs/specs/fips204-mldsa87-parameter-card.md` | 待你锁生产或废止 |
| 六条 DSA candidate | `graph.yaml` | 待 Certify；未确认不删 |
| MOD-Q 共享库 | `library/shared/f204_mod_q/` | 长期 |
| MOD-Q 探针 | `ascendc-tests/probe-f204-mod-q-host/` | Host 证据；日后可补设备探针或迁 history |
| 设计笔记 | `docs/notes/F204-ML-DSA-Zq-算术探针设计.md` | 长期 / 过时再迁 history |

---

## 8. 用户一眼验收「管理是否合格」

1. 打开 CT：能看到 permit、|Missing|、next、whitelist。  
2. 打开 `closure-tables/INDEX.md`：知道哪份是现行。  
3. 打开 `PENDING_CERT.md`：待确认 id 与话术清楚。  
4. 新代码只在 whitelist；`examples/` 无偷偷 ML-DSA。  
5. 退役有 INDEX/文首状态，不是「文件消失」。
