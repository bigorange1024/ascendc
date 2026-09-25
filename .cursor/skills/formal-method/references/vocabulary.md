# 词汇表（操作面）

权威定义：教材草案第 3 章；本表只服务 Agent 填 CT / 判许可。

| 记号 | 一句话 | 落地物 |
|------|--------|--------|
| \(T\) | 本轮目标能力 | CT `goal` |
| \(G=(V,E)\) | 能力依赖图 | `docs/specs/capability-graph/graph.yaml` |
| \(\mathrm{Dep}^*(T)\) | \(T\) 全部先决（含自身） | CT `dep_star` |
| \(\Gamma\) | 可引用证书集 | `status=certified` ∧ `gamma=true` |
| \(M=\mathrm{Missing}_\Gamma(T)\) | \(\mathrm{Dep}^*\setminus\Gamma\) | CT `missing` |
| \(\mathrm{Forbidden}\) | 禁止模板/拼法 | 台账 `X-NO-*` / `forbidden` |
| \(\mathrm{Seams}\) | 接缝顶点（两端绿≠接缝绿） | CT `seams` |
| \(\mathrm{CT}\) | 闭包表 | `docs/specs/closure-tables/<T>.yaml` |
| \(\mathrm{PermitCode}\) | 写码许可谓词 | CT `permit` |
| \(\mathsf{Dirty}\) | 上游变更作废下游证书 | 降 `candidate`，移出 \(\Gamma\) |
| \(\ell\) | 验收级别 | `probe` / `incubating` / `deliverable` |
| \(\mathsf{Next}\) | 本轮唯一合法主动作集 | CT `next_action` |

## 与能力台账（docs/specs/capability-graph）对照

见 `.cursor/skills/formal-method/references/vocab-crosswalk.md`。
