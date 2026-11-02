# examples/stable — 定型算子

**前缀**：`stable-<简述>/` 或 `stable-<简述>-vN`。

**规则**（见 Rule）：首版须从 `exp-*` **复制**晋级；修订须**新版本目录**，旧版标 **已取代**。

---

## 目录结构（2026-11-02）

```text
examples/stable/
├── ml-kem/
│   ├── ml-kem-1024/   # Ops12 ×12（cube+aiv）
│   ├── ml-kem-768/    # Ops12 ×12（2026-09-18 晋级）
│   ├── ml-kem-512/    # Ops12 ×12（2026-09-18 晋级）
│   └── INDEX.md
├── ml-dsa/
│   ├── ml-dsa-44/{aiv-ntt,cube-ntt,aiv-ntt-shard}/   # ×3 各路线（shard=多核单用例）
│   ├── ml-dsa-65/{aiv-ntt,cube-ntt,aiv-ntt-shard}/
│   ├── ml-dsa-87/{aiv-ntt,cube-ntt,aiv-ntt-shard}/
│   └── INDEX.md
├── slh-dsa/          # FIPS 205 SLH-DSA-SHAKE/SHA2 六参数（2026-10-11）
│   ├── shake/slh-dsa-shake-{128s,128f,192s,192f,256s,256f}/
│   ├── sha2/slh-dsa-sha2-{128s,128f,192s,192f,256s,256f}/
│   └── INDEX.md
└── INDEX.md
```

| 路径 | 角色 |
|------|------|
| [ml-kem/](ml-kem/INDEX.md) | ML-KEM 定型按参数组 |
| [ml-kem/ml-kem-1024/](ml-kem/ml-kem-1024/INDEX.md) | **现行**：12× Ops12 `stable-*` |
| [ml-kem/ml-kem-768/](ml-kem/ml-kem-768/INDEX.md) | **现行**：12× Ops12 `stable-*`（SIM；NPU 延后） |
| [ml-kem/ml-kem-512/](ml-kem/ml-kem-512/INDEX.md) | **现行**：12× Ops12 `stable-*`（SIM；NPU 延后） |
| [ml-dsa/](ml-dsa/INDEX.md) | ML-DSA 定型按参数组 |
| [slh-dsa/](slh-dsa/INDEX.md) | SLH-DSA-SHAKE/SHA2 定型（AIV · 六参数 × KG/Sign/Ver） |
| [ml-dsa/ml-dsa-44/aiv-ntt/](ml-dsa/ml-dsa-44/aiv-ntt/INDEX.md) | **现行**：ML-DSA-44 aiv-ntt ×3 |
| [ml-dsa/ml-dsa-44/cube-ntt/](ml-dsa/ml-dsa-44/cube-ntt/INDEX.md) | **现行**：ML-DSA-44 cube-ntt ×3 · CPU+SIM PASS（2026-10-07） |
| [ml-dsa/ml-dsa-44/aiv-ntt-shard/](ml-dsa/ml-dsa-44/aiv-ntt-shard/INDEX.md) | **现行**：ML-DSA-44 多核单用例 ×3（2026-11-02 `#交付#`） |
| [ml-dsa/ml-dsa-65/aiv-ntt/](ml-dsa/ml-dsa-65/aiv-ntt/INDEX.md) | **现行**：ML-DSA-65 aiv-ntt ×3 |
| [ml-dsa/ml-dsa-65/cube-ntt/](ml-dsa/ml-dsa-65/cube-ntt/INDEX.md) | **现行**：ML-DSA-65 cube-ntt ×3 · CPU+SIM PASS（2026-10-07） |
| [ml-dsa/ml-dsa-65/aiv-ntt-shard/](ml-dsa/ml-dsa-65/aiv-ntt-shard/INDEX.md) | **现行**：ML-DSA-65 多核单用例 ×3（2026-11-02 `#交付#`） |
| [ml-dsa/ml-dsa-87/aiv-ntt/](ml-dsa/ml-dsa-87/aiv-ntt/INDEX.md) | **现行**：ML-DSA-87 aiv-ntt ×3 |
| [ml-dsa/ml-dsa-87/cube-ntt/](ml-dsa/ml-dsa-87/cube-ntt/INDEX.md) | **现行**：ML-DSA-87 cube-ntt ×3 · CPU+SIM PASS（2026-10-07） |
| [ml-dsa/ml-dsa-87/aiv-ntt-shard/](ml-dsa/ml-dsa-87/aiv-ntt-shard/INDEX.md) | **现行**：ML-DSA-87 多核单用例 ×3（2026-11-02 `#交付#`） |

对照预研：[`../incubating/ml-kem/`](../incubating/ml-kem/INDEX.md) · [`../incubating/ml-dsa/`](../incubating/ml-dsa/INDEX.md)。  
Cube 晋级计划：[docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md](../../docs/notes/F204-ML-DSA-cube-ntt-stable晋级计划.md)。

---

## 维护

新增或取代版本 → 更新对应参数组 `INDEX.md` 与 [`../INDEX.md`](../INDEX.md)。**禁止**从 `frozen/` 抄码晋级。
