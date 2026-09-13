# graph-tests/frozen — 否决路线 / 错误实现 / 不可再用用例

**语义对齐** [`ascendc-tests/frozen`](../../ascendc-tests/frozen/INDEX.md)：

| frozen **是** | frozen **不是** |
|---------------|-----------------|
| **不可再用的用例**、**已否决实验路线**、**错误/旁路实现** | 单纯「现行不用了」的对照绿基线、收官纪要筐 |
| `frozen-<名>/` + `FROZEN.md` | 活跃交付或可抄模板 |

| Agent | 规则 |
|-------|------|
| **进门** | 读 `FROZEN.md` — 知悉错在哪、继任是谁 |
| **出门** | **禁止使用、禁止参考实现/路线** |
| **活跃入口** | 仅 [`../INDEX.md`](../INDEX.md) |

细则：[研究路线与frozen治理.md](../../docs/notes/研究路线与frozen治理.md)。

---

## 条目

| 目录 | 原角色 | 关闭原因（摘要） | 继任 |
|------|--------|------------------|------|
| [frozen-hang-rewrite-2026-09/](frozen-hang-rewrite-2026-09/FROZEN.md) | `graph_tests` hang 探针 toys E01–E20 + npu_suite | **否决旁路取证线**；不可再用/不可抄进双版本交付 | [`../enc_cann_ntt/`](../enc_cann_ntt/) · [`../aiv-kem-vector-sim/`](../aiv-kem-vector-sim/) |
