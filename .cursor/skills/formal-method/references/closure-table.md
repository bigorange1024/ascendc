# 闭包表（CT）schema

## 路径

`docs/specs/closure-tables/<T-id>.yaml`  
登记与退役：同目录 `INDEX.md` · 全产物台账见 [artifact-ledger.md](artifact-ledger.md)

## 最小字段

```yaml
version: 1
goal:
  id: T-MLDSA-V0          # 逻辑目标；对应/映射 CG 节点或「待入库」清单
  title: ML-DSA AscendC incubating v0
  level: incubating         # probe | incubating | deliverable
  io: "KeyGen/Sign/Verify I/O 对拍 liboqs 或 ref"
contract_declared: true     # C 已声明
gamma_source: docs/specs/capability-graph/graph.yaml
dep_star: []                # 仅含 CG 已有 id；缺则先入库
missing: []                 # dep_star \ Γ
seams: []
forbidden_hit: []
warn: []                    # 如 cannbot 路径缺失
permit: DENIED              # GRANTED | DENIED
next_action: Probe          # Probe | Certify | Write | Stop | Narrow
minimal_fill_head: null     # 当前队首缺项 id
fill_whitelist: []          # Probe 允许改动的路径前缀
cannbot:
  required_ops: []
  status: skipped_missing_thirdparty   # ok | skipped_missing_thirdparty | ran
updated: YYYY-MM-DD
gamma_policy: immediate       # immediate | retrospective（见 gamma-policy-retrospective.md）
missing_probe: []             # retrospective：tests_ok=false 子集；选 Probe 队首
infer_from_tests_ok: []       # retrospective：可供推论依赖、尚未入 Γ 的 id
stage_review:                 # 阶段门禁；声称完成前必填
  stage: null                 # Expand|Probe|Certify-prep|Write-prep|Archive
  verdict: pending            # pending|PASS|FAIL
  review_path: null           # docs/specs/closure-tables/reviews/…
  reviewed_at: null
notes: ""
```

评估流程：[stage-gate-review.md](stage-gate-review.md) · \(\Gamma\) 时机：[gamma-policy-retrospective.md](gamma-policy-retrospective.md)

## BuildClosureTable（薄操作版 · 已验核）

1. 确认 \(T,\mathcal{C},\ell\) 声明齐全。  
2. 从 CG 读 \(V,E,\Gamma,\mathrm{Forbidden}\)。  
3. 若实现 \(T\) 所需积木 **不在 \(V\)**：停止计算，先走 formal-method 入库（工作流 A） candidate（禁止脑补）。  
4. \(D\leftarrow\mathrm{Dep}^*(T)\)（沿 `deps` 回推；手算或脚本）。  
5. \(M\leftarrow D\setminus\Gamma\)。  
6. 填 Seams / ForbiddenHit / Warn。  
7. 算 `permit` 与 `next_action`。  
8. 落盘本 YAML；汇报【方法论】模板。

## 与第 5 章算法关系

完整 `BuildClosureTable` / `MinimalFillRound` 伪代码见教材第 5 章。  
本 Skill **强制**的是上表字段与 \(M/\mathrm{PermitCode}\) 语义；细步骤以 [ch4-5-status.md](ch4-5-status.md) 为准（未全部实战工具化）。
