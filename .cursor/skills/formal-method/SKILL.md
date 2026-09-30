# formal-method — 形式方法（能力图谱 + 闭包门禁）

> **原** `capability-graph` 与 `method-math` **已合并为本 Skill**（2026-09-25）。  
> 一套入口：管 \(G,\Gamma\) 入库，也管 CT / Missing / PermitCode / 有界写码。

## 何时使用

- **`【能力图谱】` `【能力入库】` `【闭包底座】`**：重建/扩展台账、查 \(\Gamma\)。  
- **`【方法论】` `【闭包】` `【缺项】` `【补缺】` `【PermitCode】`**：交 CT、有界补缺、写码许可。  
- **跨域冷启动**（如 **ML-DSA**）、参数换组、「从已获证能力合法派生」。  
- **【预研】** / `#交付#` 写 `examples/` 前：跨域或用户点名方法论时 **本 Skill 强制**；再叠 customspec 双锁 + cannbot（若存在）。

**普通【预研】（同域小改、不跨算法）**：可不激活本 Skill；仍走 impl-spec → pre-research。

## 双受众

| 受众 | 先读 | 要达成 |
|------|------|--------|
| **Agent** | 本节摘要 → [artifact-ledger.md](references/artifact-ledger.md) → [agent-mental-model.md](references/agent-mental-model.md) → 操作定理 | 换工作定义；产物落对目录；按 \(\mathsf{Next}\) 行动；能拒写 |
| **用户** | [`docs/research/method-math-Skill写法与使用说明.md`](../../docs/research/method-math-Skill写法与使用说明.md) §A（含 A.3.1 产物表） | 下任务、盯 CT/INDEX、确认 \(\Gamma\)、验收处置 |

用户不替 Agent 算 Missing；Agent 不替用户点 `certified`。

## Agent 如何理解（摘要）

1. 角色：**证书闭包上的有界搜索器**，不是自由写手。  
2. 每轮三问：图谱还缺哪些 id？是否 Forbidden？动作是否 ∈ `next_action`？  
3. 三式：\(M=\mathrm{Dep}^*\setminus\Gamma\)；\(\mathrm{PermitCode}\)；\(a\in\mathsf{Next}(\mathrm{CT})\)。  
4. 缺项 **只**来自 `docs/specs/capability-graph/graph.yaml` 已登记 id；缺则先入库 candidate，禁止脑补。  
5. 动手前回复里贴检查单（见文末模板）。

## 目标

1. **数据面**：杂散资产 → 机读能力图 \(G=(V,E)\)，\(\Gamma=\) certified。  
2. **控制面**：先交 CT，按 Missing 有界补缺，再 PermitCode ∧ customspec 写码。  
3. **跨域兜底口径**（见 `worked-ml-dsa-v0.md`）：\(T\) 规模由**用户当次算子命题**决定；Skill 保证能收口到可验收停点，**不**默认打满 KeyGen+Sign+Verify 全集，也不承诺一次 stable 全矩阵。

本 Skill **不**单独授权改 `examples/` 内核（仍要 pre-research/delivery + customspec）。

## 权威路径

| 产物 | 路径 |
|------|------|
| 能力台账 | `docs/specs/capability-graph/graph.yaml` |
| 能力闭包推理图 + viz | `docs/specs/capability-graph/rg-capability-base.yaml` / `.viz.html` |
| Schema / PENDING_CERT / INDEX | 同目录 `SCHEMA.md` 等 |
| 闭包表 CT | `docs/specs/closure-tables/<T-id>.yaml` |
| 使用说明 | `docs/research/method-math-Skill写法与使用说明.md` |
| 教材（定义源） | `docs/research/从已验证能力到合法派生-面向Agent预研的形式方法教材草案.tex` |

## 产物台账（生成 / 落点 / 记录 / 处置）

**完整表**：[references/artifact-ledger.md](references/artifact-ledger.md)（Agent 每轮对照；用户盯乱放与退役）。

| 面 | 根目录 | 典型产物 |
|----|--------|----------|
| 数据面 \(\Gamma\) | `docs/specs/capability-graph/` | `graph.yaml` · PENDING_CERT · rg-capability-base |
| 控制面 CT | `docs/specs/closure-tables/` | `T-*.yaml` + 该目录 INDEX（标明现行） |
| 规格 / 参数 | `docs/specs/` · `docs/notes/` | 参数卡、探针设计笔记 |
| Probe 证据 | `library/shared/` · `ascendc-tests/` | 共享原语、probe/pass 用例 |
| Write 交付 | `examples/` | **仅** GRANTED ∧ customspec |
| 退役 | `docs/history/**` · `ascendc-tests/history|frozen/` | 归档 CT/RG/笔记/探针 |

每轮必记：回写 CT · 更新相关 INDEX · evidence 真实路径 · `cg_validate`。  
处置原则：现行 CT 唯一；旧 CT/节点 **保留审计**（archived/aborted），禁止无索引静默删除。

第 4–5 章细算法：**未充分实战** → [references/ch4-5-status.md](references/ch4-5-status.md)，勿当已证黑盒。

## 证书 \(\Gamma\) 纪律

| 规则 | 说明 |
|------|------|
| 可 certified | 有测试/验收证据 |
| 升 \(\Gamma\) | **须用户确认**（`gamma` + `user_certified`） |
| Agent 默认 | 新节点 `candidate`；齐证据则 `tests_ok` + 列 PENDING_CERT |
| 禁止 | 擅自大批 `certified`；无 evidence 标 `tests_ok` |

### \(\Gamma\) 时机：`gamma_policy`

| CT.`gamma_policy` | 行为 |
|-------------------|------|
| `immediate`（默认） | 齐 `tests_ok` → 推 `Certify`、请用户升 Γ |
| **`retrospective`** | **先不升 Γ**；用 \(M_{\mathrm{probe}}=\{id:\neg\mathrm{tests\_ok}\}\) 选下一 Probe；已 `tests_ok` 可被后续 **推论依赖**。实验**成功**再批量追溯确认；**失败/中止则不升 cert** |

细则：[references/gamma-policy-retrospective.md](references/gamma-policy-retrospective.md)。  
写 `examples/` 仍要求 \(M_{\mathrm{cert}}=\mathrm{Dep}^*\setminus\Gamma=\emptyset\)（追溯确认之后），策略不偷渡 GRANTED。

## 操作定理

**T1** \(D=\mathrm{Dep}^*_G(T),\ M_{\mathrm{cert}}=D\setminus\Gamma\)（candidate ∉ \(\Gamma\)）  
　　retrospective 另计 \(M_{\mathrm{probe}}=\{id\in D:\neg\mathrm{tests\_ok}\}\) 作 Probe 队首。

**T2** \(\mathrm{PermitCode}\iff M_{\mathrm{cert}}=\emptyset\land\mathrm{Seams}\subseteq\Gamma\land\mathrm{ForbiddenHit}=\emptyset\land\mathcal{C}\)  
双锁：写 `examples/` ⟺ GRANTED ∧ 用户指定 `*-customspec.*`  
DENIED 时仅 `fill_whitelist` 内补缺。

**T3** 每轮至多一个 \(a\in\mathsf{Next}(\mathrm{CT})\)（Probe 队首 / Certify / Write / Stop）；越界 = REJECT。  
　　`gamma_policy=retrospective` 时：Probe 后默认继续 Probe，**不**每刀插入 Certify。

自动机：`Init→Expand→Probe*→Certify→Write`（+ Dirty）。retrospective 下 Certify **收束到实验成功前一批量**。详表：[automaton.md](references/automaton.md)

## 阶段门禁评估（强制 · Methodology Reviewer）

凡本 Skill 管辖的**实验 / 编码 / 闭包补缺**工作流：

1. **结束本阶段之前**（声称完成、推进下一 `minimal_fill_head`、请用户验收、或收工）必须另起 **独立 subagent**，身份为 **Methodology Reviewer**（方法论验收员）。  
2. 按 [references/stage-gate-review.md](references/stage-gate-review.md) 用 `Task` 只读审 **G1–G8**（含数学/方法论工具：`rg_validate` 等）。  
3. **FAIL** → 只改 findings → 再评（≤3 轮）；**未 PASS 禁止结束工作流、禁止开下一刀**。  
4. **PASS** → 落盘 `docs/specs/closure-tables/reviews/` + 回写 CT.`stage_review` → **才可**说「本阶段可验收」或推进队首。  

主 Agent **不得**自评 PASS。评估 PASS ≠ 用户确认 \(\Gamma\)。  
跳过仅当用户显式 `/no-stage-gate`。

## 工作流 A — 能力入库 / 重建图谱

```text
1. 读 SCHEMA + graph.yaml meta；按 W0–W7 扫资产（ingest-checklist）
2. 写节点 candidate；tests_ok 仅当 evidence 路径真实曾绿
3. cg_validate → 更新 rg-capability-base → rg_viz → PENDING_CERT / INDEX
4. 请用户确认升 Γ；未授权不 commit
```

## 工作流 B — 闭包表 / 有界派生（含 ML-DSA）

```text
1. 读本 SKILL + agent-mental-model；读 graph.yaml 得 Γ / Forbidden
2. 声明 T、ℓ、C；图缺积木 → 先走工作流 A 入库 candidate
3. BuildClosureTable → docs/specs/closure-tables/<T>.yaml
4. 汇报检查单；M≠∅ 则只 Probe 队首（+ cannbot 若需要）
5. Certify → PENDING_CERT → 等用户确认
6. GRANTED → $写方案$ → customspec → pre-research 写码
7. 写码期：engineering-notes；握手对照 eng-anti-hang Γ
```

MinimalFill 序：Forbidden/参数 → 数学积木 → golden 最低档 → 接缝 → 顶层算子。  
ML-DSA：[worked-ml-dsa-v0.md](references/worked-ml-dsa-v0.md)

## 必须搭配（硬门禁 · 禁止自研图谱）

| 组件 | 角色 | 缺则 |
|------|------|------|
| **`thirdparty/reasoning-graph-skill/`** | **唯一**合法 RG 校验/可视化/能力闭包推理积累（`rg_validate`/`rg_render`/`rg-viewer`） | **停工**：禁止自造 Cytoscape/okf/拓扑 fallback 出图或「凑合绿」 |
| **`thirdparty/cannbot-skills/`** | 同步/API/崩溃审计；与 formal-method 联用 | CT `Warn`；握手/排障不得假装已审计 |
| ascendc-engineering-notes | 写码前平台通则 | 禁写内核 |
| ascendc-impl-spec / pre-research / delivery | customspec 与目录门禁 | 禁 examples 写码 |

**自研 Cursor Skill（含本 formal-method）只做门禁与台账镜像，不得替代 reasoning-graph-skill 做图谱化。**  
能力结论须先落入 `rg-capability-base.yaml` / 战役 `docs/rg-*.yaml`，经：

```bash
python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml <rg.yaml>
python3 scripts/rg_viz.py --yaml <rg.yaml> --out <rg.viz.html>   # 内部只调 skill rg_render
```

`graph.yaml` 仅为 \(\Gamma\) 证书表；**积累主线在 RG**。`scripts/check_rg_dag.py` **无 skill 则 exit 2**（已废除拓扑 fallback）。

## 校验

```bash
# 台账（若 scripts/cg_validate.py 存在）
python3 scripts/cg_validate.py --yaml docs/specs/capability-graph/graph.yaml
# 能力闭包推理图 —— 必须走 thirdparty skill
python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py \
  --yaml docs/specs/capability-graph/rg-capability-base.yaml
python3 scripts/rg_viz.py \
  --yaml docs/specs/capability-graph/rg-capability-base.yaml \
  --out docs/specs/capability-graph/rg-capability-base.viz.html
```

## 拒写模板

```text
无法在 examples/ 下修改实现代码：方法门禁未过（PermitCode=DENIED）。

当前闭包表：<path>
原因袋 R：Missing=… / Seams未获证=… / ForbiddenHit=… / 无CT / 无customspec

请先：按 CT 补缺并经用户确认入 Γ，或收窄 T，或 $写方案$ 调整 ℓ。
在 PermitCode=GRANTED 且已指定 *-customspec.* 之前，我不会在 examples/ 内增删改内核实现。
```

## 禁令

- 无 CT 宣称闭包已满；用 customspec/STATUS/单次对拍绿替代 CT。  
- 脑补未入库能力进 \(\mathrm{Dep}^*\)；把 ML-KEM Ops12 假装覆盖 ML-DSA。  
- **参数组硬套**：未交「参数影响分析」就把另一组 \((k,\ell)/\eta/\gamma\) 改进已有 87（或任意已交付组）源码/共享库冒充新 \(T\)；同构算法也须独立 `tests_ok`（见多参数组工作模式）。  
- frozen/correctness 当模板；零垫；Host 冒充 FO；盲改 FSM。  
- 无用户确认改 certified；跳过检查单写 examples；擅自 commit/push。  
- 自造 viz 冒充官方 `rg_viz`。  
- **贪大**：一张 CT 塞多参数组或多顶层算子；无 Reviewer PASS 开下一队首。

## 汇报模板

```text
【形式方法】mode=<入库|CT|Write>  CT=<path|—>  permit=<…|—>  |M_cert|=n  |M_probe|=m
gamma_policy=<immediate|retrospective>
检查单：head=…  a∈Next=是/否  whitelist=…  customspec=…
Γ：docs/specs/capability-graph/graph.yaml
本轮动作：…
stage_review：<pending|PASS|FAIL|skipped:/no-stage-gate>  path=<reviews/…|—>
cannbot：<已跑|缺失 Warn>
未授权不提交。
```

**未 stage_review=PASS（或用户显式跳过）时，禁止写「本阶段可验收」，也禁止宣称本刀工作流已结束 / 擅自开下一队首。**  
**retrospective 下禁止每刀催升 \(\Gamma\)**；收工成功再追溯，失败不升 cert。

入库后另报：节点数 candidate/certified/forbidden；retrospective 只更新 PENDING 清单不催确认。

## references

- [gamma-policy-retrospective.md](references/gamma-policy-retrospective.md) — **先推论后追溯升 Γ**  
- [stage-gate-review.md](references/stage-gate-review.md) — **阶段完成→独立评估→再请验收**  
- [artifact-ledger.md](references/artifact-ledger.md) — **产物落点与处置（优先读）**  
- [agent-mental-model.md](references/agent-mental-model.md)  
- [vocabulary.md](references/vocabulary.md) · [vocab-crosswalk.md](references/vocab-crosswalk.md)  
- [automaton.md](references/automaton.md) · [closure-table.md](references/closure-table.md) · [dual-lock.md](references/dual-lock.md)  
- [ingest-checklist.md](references/ingest-checklist.md)  
- [worked-ml-dsa-v0.md](references/worked-ml-dsa-v0.md) · [cannbot-hook.md](references/cannbot-hook.md) · [ch4-5-status.md](references/ch4-5-status.md)  
