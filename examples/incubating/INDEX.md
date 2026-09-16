# examples/incubating — 研究中算子

**自包含**（2026-06-29）：与探针同约束，见 [用例自包含与设备全链约束.md](../../docs/engineering/用例自包含与设备全链约束.md)。

**前缀**：`exp-<简述>/`。

**规则**（见 Rule）：研究类代码**只能先写此处**；定型后**复制**到 `examples/stable/…`，本目录副本**保留**（直至显式迁 history/frozen）。

**闲置** → [../history/INDEX.md](../history/INDEX.md)。**不可再用** → [../frozen/INDEX.md](../frozen/INDEX.md)。

---

## 目录结构（2026-09-16）

```text
examples/incubating/
├── ml-kem/
│   └── ml-kem-1024/
│       ├── cube-ntt/    # Ops12 全链 · cube-ntt（6）
│       ├── aiv-ntt/     # Ops12 全链 · aiv-ntt（6）
│       └── …            # NTT/compress/stage 积木
└── INDEX.md
```

| 路径 | 角色 |
|------|------|
| [ml-kem/](ml-kem/INDEX.md) | ML-KEM 预研按参数组 |
| [ml-kem/ml-kem-1024/](ml-kem/ml-kem-1024/INDEX.md) | 路线分目录 + 积木详表 |
| [ml-kem/ml-kem-1024/cube-ntt/](ml-kem/ml-kem-1024/cube-ntt/INDEX.md) | cube-ntt 六算子 |
| [ml-kem/ml-kem-1024/aiv-ntt/](ml-kem/ml-kem-1024/aiv-ntt/INDEX.md) | aiv-ntt 六算子 |
| ~~ml-kem/ml-kem-768/~~ | **已冻结** → [`../frozen/frozen-exp-mlkem-768-incubating/`](../frozen/frozen-exp-mlkem-768-incubating/FROZEN.md) |
| ~~ml-kem/ml-kem-512/~~ | **已冻结** → [`../frozen/frozen-exp-mlkem-512-incubating/`](../frozen/frozen-exp-mlkem-512-incubating/FROZEN.md) |

**交付入口**：[`../../graph-tests/`](../../graph-tests/INDEX.md) Ops12 FIXED。

---

## 维护

新增 `exp-*` → 写入对应参数组目录并更新该组 `INDEX.md`。
