# Cursor Skills — 场景操作手册索引

**位置**：仅 `.cursor/skills/`（仓库根**无** `skills/` 目录）。  
**约定**：本仓 Skill 必须是 `.cursor/skills/<name>/SKILL.md`（勿再套业务父目录）。  
**变更**：改本目录下任意 `SKILL.md` **须用户当次确认**。

---

## 路由总表（先看这个，避免乱加载）

| 你要做的事 | 激活 | **不要**默认加载 |
|------------|------|------------------|
| 普通【预研】小改（同域） | `ascendc-impl-spec`（若需方案）→ `pre-research` + **强制** `ascendc-engineering-notes` | `formal-method`、vendor |
| `#交付#` / 晋级 | `ascendc-delivery` + engineering-notes + customspec | `formal-method`（除非用户同时要方法论验收） |
| `$写方案$` | `ascendc-impl-spec` | 写码 Skill |
| **跨域 / ML-DSA /【方法论】/【能力图谱】/ 闭包缺项** | **`formal-method`（门禁+台账）必须配合 `thirdparty/reasoning-graph-skill` + `thirdparty/cannbot-skills`** → engineering-notes → customspec → pre-research | 禁止自造出图；勿再找已删除的 `capability-graph` |
| CANN 环境 / npu-smi / profiling | 对应 `vendor/*` | 写码主链 |

**原则**：一轮任务优先 **1 个场景 Skill + engineering-notes**；方法论场景用 **`formal-method` 替代两个旧目录**。

---

## 一、方法论（跨域 / 闭包）— 1 个 Skill

| Skill | 目录 | 触发 |
|-------|------|------|
| **formal-method** | [formal-method/SKILL.md](formal-method/SKILL.md) | `【能力图谱】` `【能力入库】` `【闭包底座】` `【方法论】` `【闭包】` `【缺项】` `【补缺】` `【PermitCode】`；ML-DSA / 跨域开局 |

数据面：`docs/specs/capability-graph/` · 控制面 CT：`docs/specs/closure-tables/`  
**图谱化/能力积累（硬）**：`thirdparty/reasoning-graph-skill/`（`rg_validate`/`rg_render`）；缺则停工。  
**联用**：`thirdparty/cannbot-skills/`（同步/崩溃审计）。formal-method **不得**替代二者。  
人读说明：`docs/research/method-math-Skill写法与使用说明.md`  
Agent 理解：[formal-method/references/agent-mental-model.md](formal-method/references/agent-mental-model.md)

> 2026-09-25：原 `capability-graph` + `formal-method` **已合并**为 `formal-method`。

---

## 二、写码工作流（本仓主路径）

| Skill | 目录 | 触发 |
|-------|------|------|
| **ascendc-impl-spec** | [ascendc-impl-spec/SKILL.md](ascendc-impl-spec/SKILL.md) | `$方案$` `$写方案$` `$计划$` `$规格$` 等 → `*-customspec.*` |
| **pre-research** | [pre-research/SKILL.md](pre-research/SKILL.md) | `【预研】` `【调研】` `【实验】` `【迭代】`；须 customspec 才可改 `examples/` |
| **ascendc-delivery** | [ascendc-delivery/SKILL.md](ascendc-delivery/SKILL.md) | `#交付#` `#验收#` `#修改#`；须 customspec |

---

## 三、平台通则（写码前强制）

| Skill | 目录 | 说明 |
|-------|------|------|
| **ascendc-engineering-notes** | [ascendc-engineering-notes/SKILL.md](ascendc-engineering-notes/SKILL.md) | **不依赖触发词**；写 `examples/` / `ascendc-tests/` 内核前必读 |
| *(可选)* 路线纪要 | [references/route-and-scenario-notes.md](ascendc-engineering-notes/references/route-and-scenario-notes.md) | 仅 customspec / 任务点名时读 |

---

## 四、官方外围（vendor · 按需）

见 [vendor/README.md](vendor/README.md)。**默认不进**预研/交付主链。

| 目录 | 用途 |
|------|------|
| [vendor/cann-operator-env-config](vendor/cann-operator-env-config/SKILL.md) | CANN 环境 |
| [vendor/npu-smi](vendor/npu-smi/SKILL.md) | 设备查询 |
| [vendor/ascend-profiling-anomaly](vendor/ascend-profiling-anomaly/SKILL.md) | Profiling |

---

## 写码加载顺序

### 普通预研 / 交付

1. Rule `ascendc-development.mdc`  
2. `ascendc-engineering-notes`  
3. 用户指定的 `*-customspec.*`  
4. `pre-research` 或 `ascendc-delivery`  

### 跨域 / 方法论 / ML-DSA

1. Rule  
2. **`formal-method`**（查/补 Γ → CT → PermitCode）  
3. `ascendc-engineering-notes`  
4. cannbot-skills（若 thirdparty 存在且改握手/排障）  
5. customspec（须 `PermitCode=GRANTED`）  
6. `pre-research` 或 `ascendc-delivery`  

---

## 冲突

| 情况 | 处理 |
|------|------|
| 同一句 **【】** 与 **`#…#`** | 告警、禁止操作 |
| **`$…$`** 与 **【】** | 先 customspec，再预研写码 |
| 【预研】/ `#交付#` 无 customspec | **禁止**改 `examples/` |
| 方法论适用且 PermitCode=DENIED | **禁止**写顶层实现；仅 CT `fill_whitelist` 补缺 |
| 仍提到 `capability-graph` / `formal-method` 目录 | 视为 **`formal-method`** |

---

## customspec 样例

| 用例 | 路径 |
|------|------|
| F203 Stage1 纯向量 | `examples/incubating/exp-fips203-mlkem-pke-stage1-encode-vec/…-customspec.tex` |
| F203 Stage3 预研 | `examples/incubating/exp-fips203-mlkem-pke-stage3-routea-mod-vec/…-customspec.tex` |

## 与 Rule

恒定底线：`.cursor/rules/ascendc-development.mdc`。  
`examples/` 外（含 `ascendc-tests/`）不受 examples customspec 门禁；方法论任务仍受 CT `fill_whitelist` 约束。
