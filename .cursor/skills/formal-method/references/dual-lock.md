# 双锁：PermitCode ∧ customspec

```text
写 examples/ 内核
  ⟺ PermitCode(CT)=GRANTED          【formal-method】
  ∧ 用户指定 *-customspec.*         【pre-research / delivery】
  ∧ 已读 engineering-notes          【平台】
```

| 仅有… | 允许 | 禁止 |
|-------|------|------|
| CT 且 DENIED | 文档、CT、CG candidate、whitelist 探针 | examples 顶层算子 |
| customspec 无 CT | — | 写码（本 Skill 要求先 CT） |
| CT GRANTED 无 customspec | 准备 `$写方案$` | examples 写码 |
| 两者都有 | incubating 写码 | 绕过 Forbidden / 假绿结案 |

`docs/`、`qa/`、`library/shared` 补缺、`ascendc-tests` 探针：不受 examples customspec 锁，但仍受 CT `fill_whitelist`（若本轮声明为 Probe）。
