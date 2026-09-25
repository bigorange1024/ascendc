# Capability Graph Schema

**文件**：单文件 [`graph.yaml`](graph.yaml)（2026-09-23 拍板；多域拆分后置）  
**schema_version**：`1`

## 顶层

```yaml
version: 1
kind: capability-graph
meta:
  schema_version: "1"
  title: ...
  updated: YYYY-MM-DD
  coverage: [W0, W1, W2, W3, W4, W5, W6, W7]
  coverage_gaps: []    # 明示未覆盖项
  cert_policy: user_confirm   # 升 certified 须用户确认
  previous_tip: null   # 重建前 git tip（可选）
nodes: []
```

## 节点必填

| 字段 | 类型 | 说明 |
|------|------|------|
| `id` | string | 稳定 ID，建议 `C-…` / `X-…`（forbidden） |
| `kind` | `capability` \| `forbidden` | |
| `domain` | string | 见下 |
| `title` | string | 短标题 |
| `statement` | string | 一句话能力断言 |
| `status` | `candidate` \| `certified` \| `deprecated` \| `forbidden` | |
| `gamma` | bool | 仅 `certified` 可为 true |
| `tests_ok` | bool | 是否已有测试/验收证据 |
| `deps` | list[id] | 依赖；必须指向图中已有 id |
| `evidence` | list | 至少 0 条；`tests_ok: true` 时至少 1 条存在路径 |

## evidence 项

```yaml
- type: code|note|qa|metric|perf|rg|tool|api|skill|doc
  path: relative/from/repo/root
  note: optional
```

## domain 枚举

`math-primitive` · `kem-op` · `sig-op` · `eng-anti-hang` · `eng-perf` · `eng-fail` · `eng-opt` · `verify` · `doc-api` · `tool-cannbot` · `tool-rg` · `tool-cursor-skill` · `platform-env` · `meta`

## 可选字段

`wave`（W0–W7）、`cert_level`、`forbidden_as_template`、`seam`、`tags`、`param`、`route`
