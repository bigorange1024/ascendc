# examples/incubating — 研究中算子

**自包含**（2026-06-29）：与探针同约束，见 [用例自包含与设备全链约束.md](../../docs/engineering/用例自包含与设备全链约束.md)。

**前缀**：`exp-<简述>/`。

**规则**（见 Rule）：研究类代码**只能先写此处**；定型后**复制**到 `examples/stable/…`，本目录副本**保留**（直至显式迁 history/frozen）。

**闲置** → [../history/INDEX.md](../history/INDEX.md)。**不可再用** → [../frozen/INDEX.md](../frozen/INDEX.md)。

---

## 目录结构（2026-09-30）

```text
examples/incubating/
├── ml-kem/
│   ├── ml-kem-1024/   # Ops12 预研（aiv/cube）；残留积木已迁 history
│   ├── ml-kem-512/    # Ops12 派生中（cube-ntt + aiv-ntt）
│   └── ml-kem-768/    # Ops12 派生中（cube-ntt + aiv-ntt）
├── ml-dsa/
│   └── ml-dsa-87/
│       └── aiv-ntt/   # KeyGen/Sign/Verify 初版 + MULTI_INST
└── INDEX.md
```

| 路径 | 角色 |
|------|------|
| [ml-kem/](ml-kem/INDEX.md) | ML-KEM 预研按参数组 |
| [ml-kem/ml-kem-1024/](ml-kem/ml-kem-1024/INDEX.md) | Ops12 预研（仅 aiv-ntt/cube-ntt；积木已闲置） |
| [ml-kem/ml-kem-512/](ml-kem/ml-kem-512/INDEX.md) | Ops12 派生中（k=2） |
| [ml-kem/ml-kem-768/](ml-kem/ml-kem-768/INDEX.md) | Ops12 派生中（k=3） |
| [ml-dsa/](ml-dsa/INDEX.md) | ML-DSA 预研按参数组 |
| [ml-dsa/ml-dsa-87/aiv-ntt/](ml-dsa/ml-dsa-87/aiv-ntt/INDEX.md) | ML-DSA-87 aiv-ntt 初版 · CPU 绿 · MULTI_INST |
| 旧单路线 | 仍冻结于 [`../frozen/frozen-exp-mlkem-512-incubating/`](../frozen/frozen-exp-mlkem-512-incubating/) · [`../frozen/frozen-exp-mlkem-768-incubating/`](../frozen/frozen-exp-mlkem-768-incubating/) |

派生手册：[`docs/engineering/ops12-derive-512-768-playbook.md`](../../docs/engineering/ops12-derive-512-768-playbook.md)。

---

## 维护

新增 `exp-*` → 写入对应参数组目录并更新该组 `INDEX.md`。
