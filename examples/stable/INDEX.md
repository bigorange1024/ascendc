# examples/stable — 定型算子

**前缀**：`stable-<简述>/` 或 `stable-<简述>-vN`。

**规则**（见 Rule）：首版须从 `exp-*` **复制**晋级；修订须**新版本目录**，旧版标 **已取代**。

---

## 目录结构（2026-09-17）

```text
examples/stable/
├── ml-kem/
│   └── ml-kem-1024/
│       ├── cube-ntt/     # Ops12 ×6 MIX Cube（stable-*）
│       ├── aiv-ntt/      # Ops12 ×6 纯 AIV（stable-*）
│       └── INDEX.md
└── INDEX.md
```

| 路径 | 角色 |
|------|------|
| [ml-kem/](ml-kem/INDEX.md) | ML-KEM 定型按参数组 |
| [ml-kem/ml-kem-1024/](ml-kem/ml-kem-1024/INDEX.md) | **现行**：12× Ops12 `stable-*`（cube-ntt + aiv-ntt） |

对照预研：[`../incubating/ml-kem/ml-kem-1024/`](../incubating/ml-kem/ml-kem-1024/INDEX.md)。  
历史 Ops12 FIXED 仍可在 [`../../graph-tests/`](../../graph-tests/INDEX.md) 查阅（非 stable 编译依赖）。

---

## 维护

新增或取代版本 → 更新对应参数组 `INDEX.md` 与 [`../INDEX.md`](../INDEX.md)。**禁止**从 `frozen/` 抄码晋级。
