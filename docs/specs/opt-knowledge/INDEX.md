# opt-knowledge — PQC 平台优化知识库

> **2026-11-07**：从算子×平台 RG + 既有 notes/KB 收成 **910B3 / 950PR** 两套优化推理库。  
> **2026-11-12**：登记 `K-910-OP-DSA-AIV-FIRST` / `K-950-OP-DSA-AIV-FIRST`（单用例 AIV 主 / Cube 对照）。  
> 只收**能用于优化推理**的知识；战役挂死/假绿流水不进主链。

| 文件 | 角色 |
|------|------|
| [SCHEMA.md](SCHEMA.md) | 条目字段与准入 |
| [kb-pqc-opt-910B3.yaml](kb-pqc-opt-910B3.yaml) | 910 机读 |
| [kb-pqc-opt-950PR.yaml](kb-pqc-opt-950PR.yaml) | 950 机读（含单核加速 L3） |
| [`docs/notes/kb-pqc-opt-910B3.md`](../../notes/kb-pqc-opt-910B3.md) | 910 人读 |
| [`docs/notes/kb-pqc-opt-950PR.md`](../../notes/kb-pqc-opt-950PR.md) | 950 人读 |

## 和图谱的关系

- 算子 RG（`docs/specs/reasoning-graphs/rg-*-{910,950}.yaml`）= **能力展开**（底层技术点多）。  
- 本目录 = **平台级推理主链**（继承 / 分叉 / 下一刀）。  
- 单核在 950 上继续加速：从 `kb-pqc-opt-950PR` 的 `L3-next` 出发，勿在 stable-port L0 上原地打转。

## 快速校验 deps

```bash
python3 scripts/rg_generators/check_opt_kb_deps.py
```
