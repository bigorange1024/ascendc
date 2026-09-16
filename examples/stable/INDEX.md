# examples/stable — 定型算子

**前缀**：`stable-<简述>/` 或 `stable-<简述>-vN`。

**规则**（见 Rule）：首版须从 `exp-*` **复制**晋级；修订须**新版本目录**，旧版标 **已取代**。

---

## 目录结构（2026-09-16）

```text
examples/stable/
├── ml-kem/
│   └── ml-kem-1024/     # INDEX 空壳；原六算子已迁 history/frozen
│       └── INDEX.md
└── INDEX.md
```

| 路径 | 角色 |
|------|------|
| [ml-kem/](ml-kem/INDEX.md) | ML-KEM 定型按参数组 |
| [ml-kem/ml-kem-1024/](ml-kem/ml-kem-1024/INDEX.md) | **无活跃 stable-\***；见 history / frozen 指针 |

**当前交付**：[`../../graph-tests/`](../../graph-tests/INDEX.md) Ops12 FIXED。

---

## 维护

新增或取代版本 → 更新对应参数组 `INDEX.md` 与 [`../INDEX.md`](../INDEX.md)。**禁止**从 `frozen/` 抄码晋级。
