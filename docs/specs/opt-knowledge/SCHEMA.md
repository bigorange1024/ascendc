# PQC 优化知识库 · Schema

> 用途：支撑「从已验证优化能力 → 下一步单核/平台加速」的有界推理。  
> **准入**：能改变优化决策或解锁下一刀优化的断言。  
> **拒收**：战役刀号、假绿阶梯全文、挂死排错流水（除非凝成**硬禁令**且直接约束优化形态）。

## 条目字段

| 字段 | 必填 | 说明 |
|------|------|------|
| `id` | 是 | `K-910-*` / `K-950-*` / `K-SHARED-*` |
| `layer` | 是 | `L0-foundation` \| `L1-platform` \| `L2-operator` \| `L3-next` \| `reject` |
| `kind` | 是 | `fact` \| `inference` \| `decision` \| `question` |
| `claim` | 是 | 一条可独立采信的断言（禁塞「因此…所以…」整链） |
| `deps` | 是 | 依赖的其它 `id`（推理住在边上） |
| `applies_to` | 是 | `{platforms, routes, algs, scope}` |
| `fork` | 950 必填 | `shared` \| `stable-port` \| `batch-vf` |
| `metric_contract` | 建议 | `sigma_td` \| `t_pipe` \| `ops_s` \| `n/a` |
| `enables` | 建议 | 解锁的下一优化 / 推理动作 |
| `forbids` | 建议 | 禁止的捷径 |
| `evidence` | 是 | 路径列表（RG 节点 / notes / PERF） |
| `status` | 是 | `verified` \| `active` \| `open` \| `rejected` |

## 与既有资产分工

| 资产 | 角色 |
|------|------|
| 本目录 `kb-pqc-opt-*.yaml` | **平台优化推理**机读主链 |
| `docs/notes/kb-pqc-opt-*.md` | 人读展开 + 怎么用 |
| `docs/specs/reasoning-graphs/rg-*-{910,950}.yaml` | 算子级技术图（底层能力多在此） |
| `docs/rg-ascendc-engineering.yaml` | 正确∧不卡机制（优化前提，非加速日记） |
| `docs/notes/ascendc-engineering-kb.md` | 写码工程 KB（同步/假绿）；优化推理时**只取硬禁与度量契约** |
| 分线 `Encrypt-*-kb.md` 等 | 路线不变量；并入 `deps`/`evidence`，不双写战役台账 |

## 950 单核加速推理入口

默认从 `kb-pqc-opt-950PR.yaml` 的 `L3-next` + `fork: batch-vf` 问题出发；  
先确认 `K-950-PORT-NO-SINGLE-CORE-JUMP`，再选 R1 积木，禁止把满核 56/28 增益误读成单核优化成功。
