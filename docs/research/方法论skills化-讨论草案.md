# 数学工具方法论 → Skills 化（讨论草案 · 全面版）

**状态**：讨论稿（**未**改 `.cursor/skills/`；实施须当次确认）  
**日期**：2026-09-21（相对首稿加厚：词汇表、三工具映射、CT/PermitCode、双锁、RG 对照、演练剧本、拍板矩阵）  
**目的**：把「已验证能力 → 合法派生」收成 Agent **可触发、可门禁、可验收** 的 Skill 包，供晚间拍板。  
**权威源**（Skills 只摘操作面，不另立定理）：

| 源 | 路径 | Skills 里怎么用 |
|----|------|-----------------|
| 形式教材 | `docs/research/从已验证能力到合法派生-面向Agent预研的形式方法教材草案.tex` | `references/` 链章节；定义以教材为准 |
| 领导短讲口径 | `qa/2026-09/2026-09-01-有界演示路径拓扑与合稿衔接片删除.md`（两阶段收口） | 对外讲义 / T-colleague 分轨 |
| 简报摘抄 | `docs/reports/Agent预研形式方法-方法论精髓与效果-简报.tex` | 可选速查；**不以简报替代教材** |
| 压力床文书 | `docs/specs/fips203-mlkem768-p1-gap-and-cases.md` 等缺项对照 | method card / CT 填表示例 |
| 推理图谱 | `docs/rg-*.yaml` + `docs/history/rg/*`；工具曾在 `thirdparty/reasoning-graph-skill`（现机混装风险见 §5） | `method-rg-bridge` |

---

## 0. 我们现在有什么（碎片地图）

| 层 | 已有资产 | 现状问题 |
|----|----------|----------|
| **形式教材** | 依赖闭包 / 合法拼装 / 作业自动机；`BuildClosureTable` / `PermitCode` / `GateCheck` / `MinimalFillRound` / `DirtyPropagate` | Agent **不会主动**按教材算 $\mathrm{Dep}^*$ / Missing；多为人读 |
| **对外口径** | 两阶段：**补缺 → 推进**（09-01）；合法拼装三句；不必对领导展开记号 | 同事向讲义 **T-colleague-brief 仍开**；Agent 侧也未固化两阶段检查清单 |
| **工程流程 Skill** | `pre-research` / `ascendc-impl-spec` / `ascendc-delivery` / `engineering-notes` | 管 **写码许可与目录（customspec）**，不管「缺项是否算清」；教材明确：**customspec/STATUS 替代不了 CT** |
| **推理图谱** | `docs/rg-*.yaml`；Encrypt hang / decrypt / engineering KB | **有意未进** `.cursor/skills/`；与形式方法 **两套语言** 未钉接合；vendor 源曾登记 `thirdparty/reasoning-graph-skill`，现机可能混在 `sha3-ascendc-opt` |
| **压力床证据** | Ops12 1024/768/512；Decaps CT；Encrypt hang 图谱战役；768/512 缺项对照文书 | 「方法有效」有案例，缺 **可复用操作手册** |
| **演示资产** | `docs/reports/methodology-demo/*` 有界/无序并排页 | 给人看；未变成 Agent 门禁产物 |
| **打开项** | T-colleague-brief / T-bootstrap / T7(ML-DSA) / T-WebViz | 正好对应 skills 化后的对外讲义、冷启动、跨域样例、可视化 |

**一句话诊断**：方法在教材与战役里已经「会用」；Agent 侧缺少 **第一等公民 Skill** 把「先交闭包表 / CT，再写码」变成硬门禁，而不是散文提醒。现有 Skill 解决的是 **写在哪**；方法论要解决的是 **凭什么现在允许写**。

---

## 1. 目标与非目标

### 1.1 Skills 化要达成什么

1. **可检查**：【预研】/挂死诊断/参数换组任务，必须产出可机读的闭包表（CT）/缺项表/禁止表，禁止口头「我觉得齐了」。  
2. **可挂钩**：与 `customspec` / `#交付#` / NPU 上机纪律 **正交叠加**——方法管「该不该写、缺什么」；现有 skill 管「写在哪、怎么验」。  
3. **可追溯**：缺项闭合 ↔ RG 节点（open/answered/retracted）可互指；证书变更可走 Dirty。  
4. **可对外**：同一套内部对象，分轨输出：同事讲义（记号可露）vs 领导短讲（两阶段白话）。  
5. **可跨域**：换 ML-DSA（T7）或其它领域时，只换 domain 图 / $\Gamma$ 源，不换流程 Skill。  
6. **可演练**：至少一条「拒写 → 补缺 → 许可写」剧本，证明门禁不是走过场。

### 1.2 非目标（第一刀不做）

| 不做 | 原因 |
|------|------|
| 完整定理证明器 / 自动机实现 | 教材已给定义；Skills 只要操作面 |
| 自动从 FIPS PDF 抽 $\mathrm{Dep}^*$ | 过早；先人工制表 + 可选 YAML |
| WebViz 产品化（T-WebViz） | 依赖 M1–M3 产物稳定 |
| 承诺 T-bootstrap「压掉月级底层用例」 | 方法**超出范围**；RG 是否能对上 **单独立项验证** |
| 常驻 keepalive /「为方法服务」占卡进程 | 方法是文档+门禁，不是运维常驻 |
| 把整本教材搬进 `SKILL.md` | 膨胀即死；定理留 PDF |

---

## 2. 概念层：三件数学工具 ↔ Skill 职责

教材主张用三类工具分别管三件事；Skills 化时 **一对一对上职责**，避免一个大杂烩。

| # | 数学工具 | 回答什么 | 核心对象 | 建议 Skill 职责 |
|---|----------|----------|----------|-----------------|
| A | **依赖图 + 闭包** | 完成 $T$ 理论上要齐谁；已有什么、还缺什么 | $G=(V,E)$，$\mathrm{Dep}^*(T)$，$\Gamma$，$\mathrm{Missing}_\Gamma(T)$ | `method-math-core` + `method-closure-gap`：制表 |
| B | **形式语言 / 合法拼装** | 哪些组合允许、哪些必须拒绝 | $L$，$\mathrm{Forbidden}$，接缝 $\mathsf{compose}$（组合不免费） | 同 core 的 vocabulary + write 的 ForbiddenHit；写码前检 |
| C | **作业过程自动机** | 一次任务允许哪些步骤、何时可引用 | 转移 $\mathsf{Expand}/\mathsf{Probe}/\mathsf{Certify}/\mathsf{Dirty}$；$\mathrm{PermitCode}$ / $\mathrm{GateCheck}$ | `method-write-permit`：ALLOW/BLOCK |

**对外两阶段（领导/同事短讲，09-01）** 与上表的关系：

| 对外阶段 | 内部实际在跑 | 不要对外展开的词 |
|----------|--------------|------------------|
| **1. 补缺** | A 产清单 + B 约束下 $\mathsf{Probe}/\mathsf{Certify}$ 消 $M$ | $\mathrm{Dep}^*$、形式语言、白名单… |
| **2. 推进** | C：当前态 + 下一刀（通常=清单最前未绿项） | 自动机、门禁谓词… |

Skills **对内**必须保留 A/B/C 全套；**对外讲义**只暴露两阶段 + 合法拼装三句。

### 2.1 最小词汇表（Skill `references/vocabulary.md` 候选）

| 记号 / 词 | 一句话 | Agent 落地物 |
|-----------|--------|--------------|
| $T$ | 本轮目标能力（算子/接缝/级别） | method card「Goal」 |
| $G=(V,E)$ | 能力依赖 DAG | 规格图 / `rg-*.yaml` / 参数卡依赖节 |
| $\mathrm{Dep}^*(T)$ | 从 $T$ 沿入边回推的全部先决（含自身） | 闭包栏 |
| $\Gamma$ | 当前可引用证书集 | STATUS / registry / pass 探针路径列表 |
| $\mathrm{Missing}_\Gamma(T)$ | $\mathrm{Dep}^*(T)\setminus\Gamma$ | 缺项栏；空 $\Leftrightarrow$ 闭包已满 |
| $\mathrm{Forbidden}$ | 禁止拼法/模板（如 frozen、correctness vendor） | 否定栏 |
| $\mathrm{Seams}$ | 接缝顶点；**不**因两端已绿而自动入 $\Gamma$ | 接缝栏 |
| $\mathrm{CT}$ | 闭包表（至少 $T,\Gamma,\mathrm{Dep}^*,M$；扩展 Seams/ForbiddenHit/$\ell$） | **method card 本体** |
| $\mathrm{PermitCode}(\mathrm{CT})$ | $M=\emptyset \land \mathrm{Seams}\subseteq\Gamma \land \mathrm{ForbiddenHit}=\emptyset \land \mathcal{C}$ 已声明 | GRANTED / DENIED |
| $\mathsf{Dirty}$ | 上游变更作废下游证书 | Dirty 清单；禁假装仍绿 |
| $\ell$ | 验收级别（device / incubating / deliverable…） | Exit criteria |
| 两阶段 | 补缺 → 推进 | 对外摘要；对内仍跑四步工作流 |

**四步工作流**（简报/教材，嵌进 Skill checklist）：

1. **目标声明**：$T$、I/O、$\ell$ 齐  
2. **闭包展开**：`BuildClosureTable` → CT  
3. **最小补缺**：`MinimalFillRound` 消 $M$；forbid 落笔  
4. **闭环写回**：`Certify` → INDEX/STATUS；该脏则 `DirtyPropagate`

---

## 3. 建议的 Skill 包架构

> 原则：**一个 Skill = 一种触发场景 + 一份强制清单 + 少量 references**；形式定义进 `references/`，长证明链教材 PDF。

### 3.1 概念完整切分（讨论用）

```
.cursor/skills/
├── INDEX.md                          # 登记触发词与加载顺序
├── method-math-core/                 # ★ 形式核心
│   ├── SKILL.md                      # 何时用、强制产物、禁令、两阶段对外口径
│   └── references/
│       ├── vocabulary.md             # §2.1
│       ├── two-phase.md              # 对外补缺/推进（09-01）
│       ├── closure-table.md          # CT 各栏说明 + 与 PermitCode
│       └── checklists.md             # 四步工作流勾选
├── method-closure-gap/               # ★ 算闭包与缺项（可与 core 合并）
│   ├── SKILL.md                      # 输入 T,Γ → 输出 Missing + 建议探针
│   └── references/
│       └── worked-examples.md        # Decaps CT；768 P1 缺项对照摘要
├── method-write-permit/              # ★ 写码许可（与 customspec 双锁）
│   └── SKILL.md                      # GateCheck；拒写模板；许可后才动 examples/
├── method-rg-bridge/                 # ★ 方法论 ↔ 推理图谱
│   ├── SKILL.md                      # 何时开/改 rg；校验命令；上机前决策节点
│   └── references/
│       └── vocab-crosswalk.md        # Dep*↔祖先；Missing↔open Q/D …
├── reasoning-graph/                  # （可选）精简 vendor
│   └── SKILL.md                      # 操作手册（现 thirdparty 内容）
└── （现有）pre-research / delivery / impl-spec / engineering-notes / vendor/*
```

**合并选项**（拍板用）：

| 方案 | 内容 | 优点 | 缺点 |
|------|------|------|------|
| **A. 一分** | 单 Skill `method-math`（含 core+gap+permit；RG 另挂或 appendix） | 加载简单；强制门禁不易漏 | SKILL.md 易胖 |
| **B. 二分** | `method-math`（制表+许可）+ `method-rg-bridge` | 日常预研与挂死战役分离 | 需 INDEX 写清何时两个都开 |
| **C. 三分+** | 上图完整切分 | 概念最清晰；好单独演进 | Agent 加载顺序长；维护成本高 |

**推荐讨论起点**：**方案 B**（日常一条龙 + 战役另开 RG 桥）；M1 先做 `method-math` 薄包，RG 仍 thirdparty 只读。

### 3.2 各 Skill 规格卡

#### 3.2.1 `method-math-core`（或并入 `method-math`）

| 项 | 建议 |
|----|------|
| **触发** | `【方法论】` `【闭包】` `【缺项】` `【补缺】`；**且** `【预研】` **默认前置**（推荐强制） |
| **强制读** | vocabulary + two-phase + closure-table（短）；长证明链教材 |
| **强制产物** | method card = CT（见 §4） |
| **禁令** | 未填 Missing 禁止宣称可写码；禁止 frozen/correctness 当默认模板；禁止「对拍过」冒充闭包已满；禁止两块已绿默认接缝已绿 |
| **对外** | 若任务是讲义/汇报：优先两阶段白话；记号放附录 |

#### 3.2.2 `method-closure-gap`

| 项 | 建议 |
|----|------|
| **输入** | $T$（算子/规格节）；$\Gamma$ 指针（STATUS、registry、pass-*、stable INDEX） |
| **输出** | 闭包表 + 缺项表（每项：建议探针路径 / 级别 $\ell$）+ 已知 Forbidden + Seams |
| **工具演进** | 短期：人工填 YAML/MD；中期：脚本对 capability/rg 求祖先集并 diff $\Gamma$ |
| **与图谱** | 缺项 ↔ `Q-*` / open `D-*`；获证 ↔ answered + evidence 路径 |

#### 3.2.3 `method-write-permit`

与 `pre-research` / `ascendc-delivery` **双锁**（教材定理 $\mathrm{PermitCode}$ v0）：

```
写 examples/ 代码
  ⟺ 已有用户指定的 *-customspec.*          【现有】
  ∧ PermitCode(CT) 为真
      即 Missing=∅ ∧ Seams⊆Γ ∧ ForbiddenHit=∅ ∧ 目标声明齐
     或：本轮明确「仅补缺」且改动 ⊆ 许可清单（MinimalFillRound）
  ∧（若声明 CT 路径/指标）五指标/reject 表已锁
```

**拒写模板（建议固化进 Skill）**：

```text
无法在 examples/ 下修改实现代码：方法门禁未过（PermitCode=DENIED）。

当前 method card：<path>
原因袋 R：Missing=… / Seams未获证=… / ForbiddenHit=… / 无CT

请先：补缺并 Certify，或收窄本轮许可清单，或 $写方案$ 调整 T/ℓ。
在 PermitCode=GRANTED 之前，我不会在 examples/ 内增删改内核实现。
```

**注意**：`docs/` / `qa/` / 探针玩具 / method card 本身 **不受** 此锁；与现有「无 customspec 禁写 examples」并列，不是替代。

#### 3.2.4 `method-rg-bridge`

| 场景 | Agent 行为 |
|------|------------|
| 新战役（挂死/换参数/跨域） | 先 method card → 再 `rg-*.yaml` 骨架 |
| 学到新事实 | RG 加 F/J；复审下游；回写 Missing / Dirty |
| 上机前 | RG 上「仅剩必须上机」决策节点 + 期望/反馈分支 |
| 校验 | `rg_validate.py` / `check_rg_dag.py` 列入 checklist |

**词汇对照（`vocab-crosswalk.md` 候选）**：

| 形式方法 | 推理图谱（约） |
|----------|----------------|
| $V$ / 能力点 | 节点 `C-*` / `I-*` / 能力类 |
| $\mathrm{Dep}^*$ 祖先 | deps / 入边闭包 |
| $\mathrm{Missing}$ | open `Q-*` / 未回答 `D-*` |
| $\Gamma$ / Certify | answered + evidence 路径 |
| $\mathrm{Forbidden}$ / retracted | forbid / retracted / 禁边 |
| $\mathsf{Dirty}$ | 下游需复审；证据作废 |
| $\mathrm{CT}$ | 战役开局「审计切片」+ method card 互链 |
| 上机决策 | 决策节点；期望/反馈分支 |

### 3.3 与现有 Skills 的加载顺序（建议）

```
Rule (ascendc-development)
  → method-math（core+gap）     【新】形式词汇 + CT
  → ascendc-engineering-notes   平台约束
  → ascendc-impl-spec           customspec（$写方案$）
  → method-write-permit         【新】PermitCode 双锁
  → pre-research | ascendc-delivery
  → method-rg-bridge            战役/挂死时
  → vendor/*                    按需（env / npu-smi / profiling）
```

**冲突表扩展**（写入 INDEX 候选）：

| 情况 | 处理 |
|------|------|
| 【预研】写 examples 但无 customspec | **现有**：禁写 |
| 【预研】有 customspec 但无 method card / Permit DENIED | **新**：禁写实现；允许只改文档/探针 |
| 【方法论】仅制表 | 只跑 method-math；不写码 |
| 【】与 `#` 同句 | 仍按现 INDEX：告警、禁操作 |
| `#交付#` | 要求「闭包已空」**声明** + registry；是否强制附 CT 见 §8 |

---

## 4. 产物：Method card = 工程化 CT

### 4.1 落盘位置（二选一拍板）

| 选项 | 路径 | 适合 |
|------|------|------|
| **S1 跟规格** | `docs/specs/<case>-closure.md`（或 `-ct.md`） | 参数组迁移、长期目标（768/512） |
| **S2 跟战役** | `qa/artifacts/method/<date>-<slug>/method-card.md` | 挂死、短预研、一次性诊断 |
| **S3 跟用例** | `examples/incubating/exp-*/METHOD_CARD.md` | 与 STATUS 同目录；易丢跨用例依赖 |

**推荐**：默认 **S1（跨用例目标）+ S2（战役）**；incubating 内 STATUS **链到** card，不强制每 exp 一份完整 CT。

### 4.2 最小模板（Agent 强制字段）

```markdown
# Method card / CT — <T>
- Date / Agent tip:
- Goal T:          # 能力 id + 人话
- Level ℓ:         # device | incubating | deliverable | …
- I/O + 验收口径:
- Dep*(T):         # 列表或链到 yaml/图
- Gamma (certified):  # 每项：路径 + 证据（STATUS/registry/pass）
- Missing_Gamma(T):   # 每项：拟补缺手段 + 探针目录
- Seams:           # 接缝；是否已入 Γ
- Forbidden / ForbiddenHit:
- Minimal patch this round:  # ⊆ Missing 的许可清单
- Dirty watch:     # 本轮可能作废谁
- CT locked?       # 若涉及 reject/CT 路径：指标表引用
- Write-code permit: GRANTED | DENIED (R=…)
- RG: docs/rg-….yaml (nodes touched) | none
- Exit criteria: CPU / SIM_DIRECT / NPU / RT / KAT …
- Two-phase summary (对外一句): 补缺=…；推进下一刀=…
```

**硬规矩**：没有 method card → **禁止**在 `examples/` 开新顶层实现（「仅补缺探针」须在 card 的许可清单内显式写出）。  
文档/qa/method card 本身、`ascendc-tests/` 探针（非 examples）规则另议——建议：**探针也鼓励填微型 CT**，但不与 customspec 双锁绑死。

### 4.3 与现有文书的分工（防打架）

| 文书 | 回答 | 不回答 |
|------|------|--------|
| **method card / CT** | 凭什么现在允许实现；缺谁；禁什么 | 具体 tiling / launch 细节 |
| **customspec** | 打算怎么实现（方案） | 闭包是否已满 |
| **STATUS / INDEX** | 实现结果与命令 | 许可谓词 |
| **baseline-registry** | 交付基准与缺项登记 | 瞬时 PermitCode |
| **rg-*.yaml** | 战役推理与证据链 | 替代 CT（可互链） |
| **参数卡** | 几何/长度/禁零垫 | 本轮 Missing 动态集 |

---

## 5. Vendor / RG 源厘清（实施前必做调查）

| 事实 | 含义 |
|------|------|
| 2026-09-09 纪要：RG skill 入 `thirdparty/reasoning-graph-skill/`，**不** vendor 进 `.cursor/skills` | 历史决策：工具只读引用 |
| 现机 `thirdparty/` 可见 `sha3-ascendc-opt`（Drive 包）；`ANALYSIS_REPLACE` 提示曾与 reasoning-graph 包混名 | **有混装风险**；skills 化前要核对真正 RG `SKILL.md` / `rg_validate.py` 落点 |
| `docs/rg-*.yaml` + `docs/history/rg/*` 已是仓内一等公民 | bridge skill 应绑定这些路径 + 校验脚本，而不是绑死某个 zip 名 |

**拍板选项**：

1. 继续 thirdparty 只读 + `method-rg-bridge` 写「去哪读」  
2. 精简 vendor 进 `.cursor/skills/reasoning-graph`（须确认许可与体积）  
3. 只把 `scripts/rg_validate.py` / `check_rg_dag.py` 留在仓内 scripts，skill 只写操作

---

## 6. 分阶段落地（M0–M6）

| 阶段 | 做什么 | 验收 | 体量 |
|------|--------|------|------|
| **M0 讨论锁卡** | 本草案；粒度/强制强度/vendor/命名 | §8 拍板填空 | 今晚 |
| **M1 薄 Skill** | 建 `method-math`：词汇+两阶段+CT 模板；INDEX 登记；【预研】强制先填卡 | 一次演练产出合规 card（可用历史 Decaps/768 复盘填，不必真写码） | 小 |
| **M2 双锁** | `PermitCode` 挂进 pre-research；DENIED 拒写模板 | Agent **拒写一次** + 许可后写一次（可用玩具 exp） | 小 |
| **M3 RG 桥** | 厘清 vendor；`method-rg-bridge`；选一条 hang 史「只改图谱不瞎上机」复盘 | validate OK；决策节点齐全；与 card 互链 | 中 |
| **M4 半自动** | 脚本：YAML 求祖先、diff Missing、可选 Forbidden 扫描 | 768/512 缺项表可复算或 diff | 中 |
| **M5 对外** | T-colleague-brief = references 精修 + 演练剧本；领导轨维持两阶段 | 同事能跟讲义复述 Missing/Forbidden（白话+记号附录） | 中 |
| **M6 跨域** | T7 ML-DSA：同一 card 流程，新 domain 图 | 能开 DSA 闭包表而不改流程 skill | 大 |

**建议第一刀**：**只做 M1**（薄核心+模板+INDEX），M2 作为紧随的第二刀；不碰自动化与 WebViz。

---

## 7. 演练剧本（验收用，非正式测试计划）

### 7.1 剧本 α — 拒写

1. 用户：`【预研】` 在某 incubating 写新顶层，只给 customspec，**不**给 method card。  
2. Agent：建/索要 card；算得 $M\neq\emptyset$ → `DENIED` + 拒写模板。  
3. 验收：examples 内核无改动；card 落盘。

### 7.2 剧本 β — 补缺后许可

1. 在 α 基础上：用户确认许可清单=某一 Missing 项（探针级）。  
2. Agent：只动探针/补缺范围；Certify 后更新 $\Gamma$；重算 Permit。  
3. 若仍缺接缝：继续 DENIED；若满：GRANTED 再写顶层。  

### 7.3 剧本 γ — Dirty

1. 上游 SHA3/NTT 接口变更。  
2. Agent：`DirtyPropagate` 列出下游；相关 STATUS 不得继续当绿证；card 重开 Missing。  

### 7.4 剧本 δ — 对外分轨

1. 同一 CT：对内保留记号；对外摘要只写两阶段 + 合法三句。  
2. 验收：同事讲义草稿不堆自动机词；附录可链教材。

---

## 8. 今晚建议拍板的问题（带倾向）

| # | 问题 | 草案倾向 | 你的选择 |
|---|------|----------|----------|
| 1 | 粒度：一分 / 二分 / 三分+ | **二分**（method-math + rg-bridge） | |
| 2 | 【预研】是否强制 method card | **是** | |
| 3 | `#交付#` 是否强制附 CT | **声明闭包已空即可**；完整 CT 可选附 | |
| 4 | RG vendor | **暂维持 thirdparty 只读**；先 bridge | |
| 5 | 与 sha3 包解绑 | **要做调查**；混装则迁出 RG 源 | |
| 6 | 第一刀 | **仅 M1** | |
| 7 | 命名 | **`method-math`**（对外可称「有界推进」） | |
| 8 | card 落盘 | **S1+S2**（specs + qa/artifacts/method） | |
| 9 | 跨域下一步 | **先 T-colleague-brief（M5 材料）**，T7 稍后 | |
| 10 | 探针 `ascendc-tests/` | **鼓励微型 CT，不双锁** | |

### 8.1 会后结论栏（空白）

```text
拍板：
- 粒度：
- 第一刀：
- RG vendor：
- 强制【预研】method card：是/否
- #交付# CT：强制附 / 仅声明 / 否
- 命名：
- card 落盘：
- 下一步打开项优先：T-colleague-brief / T7 / T-bootstrap / 其它
下一步提交范围：（改 skills 前再要一句确认）
```

---

## 9. 与打开项 / 风险

### 9.1 TODO 映射

| TODO | Skills 化后 |
|------|-------------|
| **T-colleague-brief** | = M5；references 精修 + α/δ 剧本；与领导 v4 短讲分轨 |
| **T-bootstrap** | card 上「冷启动最小 $\Gamma$」专节；**不承诺**压月级；RG 对照单独立项 |
| **T7 ML-DSA** | = M6；复用同一 skill，换 domain |
| **T-WebViz** | 可视化 Dep*/门禁流；**M1–M3 后**再规划 |
| Encrypt/Decrypt hang P0 | 已有 rg；收编进 method-rg-bridge 操作例 |

### 9.2 风险与纪律

| 风险 | 缓解 |
|------|------|
| Skill 膨胀成第二本教材 | SKILL.md ≤ 操作；定理进 references / 链 PDF |
| 与 customspec 双重门禁打架 | 写清：customspec=怎么做；CT=该不该做 |
| Agent 填空表走过场 | Missing 每项可指到 STATUS/探针/`F-*`；抽查 validate |
| 两套词（形式 vs RG） | bridge 固定对照表 |
| 改 skills 未确认 | 继续 INDEX：「须用户当次确认」 |
| 「为方法」开常驻进程 | **禁止**；无 keepalive |
| 对外讲砸成术语课 | 两阶段 + 合法三句；记号附录可选 |

### 9.3 反模式清单（写进 Skill 禁令）

1. 把 `frozen/` / correctness `vendor/` 当默认实现模板  
2. 「CPU 对拍过」⇒ 宣称闭包已满 / 可交付  
3. $A,B\in\Gamma$ ⇒ 接缝 $A\circ B$ 自动入 $\Gamma$  
4. 换参数组时零垫凑核数 / 套错 polyvec 宽度  
5. 无 CT 先写顶层，事后补表  
6. 上游已变仍引用旧 STATUS 当 $\Gamma$  
7. 把性能优化主线与「补缺合法」混为一谈  

---

## 10. 可选：薄 `SKILL.md` 骨架预览（**勿直接落盘**，仅讨论）

```markdown
# method-math — 有界推进 / 闭包表门禁

## 何时使用
- 【方法论】【闭包】【缺项】【补缺】
- 【预研】写 examples/ 实现之前（强制）

## 强制产物
- method card（CT 模板见 references/checklists.md）

## 写码双锁
- customspec（既有）∧ PermitCode(CT)=GRANTED
- 否则输出拒写模板，禁止改 examples/ 内核

## 必读 references
- vocabulary.md / two-phase.md / closure-table.md

## 禁止
- （反模式清单 §9.3）

## 链出
- 教材 PDF；768/512 缺项对照；rg-bridge（战役时）
```

---

## 11. 维护约定

- 讨论定稿后：可开 `qa/YYYY-MM-DD-方法论skills化.md` 纪要；可缩写进 `AGENT_HANDOFF` P1。  
- **实施改 `.cursor/skills/` 前再要你一句确认**（与 INDEX 纪律一致）。  
- 本文件是 **research 讨论稿**，不是 Skill 正文；结论未填前不视为流程生效。

---

**一页纸总结（给今晚开场）**：

> 现有 Skill 管「写在哪」；教材管「凭什么写」。Skills 化 = 把 $\mathrm{CT}$ / $\mathrm{PermitCode}$ 变成与 customspec 并列的硬门禁，对外仍说「补缺→推进」。第一刀只加薄 `method-math` + 模板，不自动证明、不 WebViz、不承诺压冷启动月级。
