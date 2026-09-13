# graph-tests/frozen — 否决路线 / 错误实现（只读判决）

**语义对齐** [`ascendc-tests/frozen`](../../ascendc-tests/frozen/INDEX.md)：

| frozen **是** | frozen **不是** |
|---------------|-----------------|
| **不可再用的用例**、**已否决的实验路线**、**错误实现** 的关闭判决 | 「以后可能不用」的文档、计划、FEEDBACK、对照基线 |
| `frozen-<原名>/` + `FROZEN.md`（为何关闭 + 继任） | 历史纪要仓库 / 知识备份盘 |

| Agent | 规则 |
|-------|------|
| **进门** | 只读 `FROZEN.md` / 本 INDEX — 弄清**错在哪、继任是谁** |
| **出门** | **禁止使用、禁止参考实现/路线**（不得抄码、不得当模板、不得跑测） |
| **活跃入口** | 仅 [`../INDEX.md`](../INDEX.md) 现行战役 |

细则：[研究路线与frozen治理.md](../../docs/notes/研究路线与frozen治理.md) · Rule §`**/frozen/`**。

---

## 当前条目

（空）— 尚无已判决迁入的否决用例/错误实现。

> **说明（2026-09-13）**：原 hang 探针 toys（错误/旁路实现）已**删除**，不进 frozen。  
> 其计划/FEEDBACK 属历史纪要，落在 [`docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/`](../../docs/research/Encrypt-NPU粘性挂-探索收官-2026-09__br-kem-2launch-sticky-1534/)，**不是** frozen。  
> EN15/EP06 等仍作**对照基线**留在活跃树，亦**不是** frozen。

---

## 何时才迁入此处

同时满足才 `mv` → `frozen/frozen-<名>/` 并写 `FROZEN.md`：

1. 已判定为 **错误实现** 或 **否决路线**（明确「不可再走」）；且  
2. 需要留判决书防止后人重踩；且  
3. **不是**单纯「被现行方案取代但仍可作对照的绿基线」。
