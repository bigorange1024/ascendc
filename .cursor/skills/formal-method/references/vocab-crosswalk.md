# 词汇对照（教材 · CG · 旧 RG）

| 形式方法 | 本能力图 CG | 旧战役 RG（约） |
|----------|-------------|-----------------|
| \(V\) 能力点 | `kind: capability` 节点 | 部分 `fact` / 隐式积木 |
| \(E\) 依赖 | `deps: []` | `deps` |
| \(\Gamma\) | `status: certified` ∧ `gamma: true` | answered + evidence |
| \(\mathrm{Missing}\) | Dep* 中非 Γ | open `Q-*` / 未证积木 |
| \(\mathrm{Forbidden}\) | `status: forbidden` 或 `forbidden_as_template: true` | forbid / retracted |
| \(\mathsf{Dirty}\) | 证据路径变更 → 降回 candidate，移出 Γ | 下游复审 |
| 接缝 compose | `seam: true` 的能力边（可选字段） | 组合类 inference |

**certified 现行门禁**：测试证据齐 + **用户确认**（见 SKILL「证书纪律」）。
