# docs/specs/capability-graph — 工程能力图谱

**能力清单台账（W0–W7，非推理）**：[`graph.yaml`](graph.yaml)  
**能力闭包推理图谱**：[`rg-capability-base.yaml`](rg-capability-base.yaml)  
**官方可视化**：[`rg-capability-base.viz.html`](rg-capability-base.viz.html)  
（`scripts/rg_viz.py` + `thirdparty/reasoning-graph-skill`；体例 Q→F→J→D）  
**Schema**：[`SCHEMA.md`](SCHEMA.md)  
**Skill**：[`.cursor/skills/formal-method/SKILL.md`](../../../.cursor/skills/formal-method/SKILL.md)（原 capability-graph + method-math 已合并）  
**产物落点 / 退役**：[`.cursor/skills/formal-method/references/artifact-ledger.md`](../../../.cursor/skills/formal-method/references/artifact-ledger.md)  
**待确认 / 确认记录 Γ**：[`PENDING_CERT.md`](PENDING_CERT.md)

## 拍板

1. 全量覆盖 **W0–W7**。  
2. 单文件 `graph.yaml` 台账。  
3. `certified` = 测试认可 **且须用户确认**。  
4. 可视化必须走官方 `rg_viz`。  
5. **2026-09-25** 目录迁入 `docs/specs/capability-graph/`（不再使用顶层 `docs/capability/`）。

## 统计

以 `python3 scripts/cg_validate.py --yaml docs/specs/capability-graph/graph.yaml` 为准。  
RG：`python3 thirdparty/reasoning-graph-skill/scripts/rg_validate.py --yaml docs/specs/capability-graph/rg-capability-base.yaml`。

## 与其它图谱

| 路径 | 角色 |
|------|------|
| 本目录 | 能力台账 + 能力闭包推理视图 |
| [`../reasoning-graphs/`](../reasoning-graphs/) | 现行工程/路线推理图 |
| [`../../history/reasoning-graphs/`](../../history/reasoning-graphs/) | 退役战役图 |
| [`../closure-tables/`](../closure-tables/) | 任务闭包表 CT |
