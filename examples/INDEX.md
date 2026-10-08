# examples — 算子计算说明索引

**本 INDEX 的重点**：说明 `examples/` 下**每个子目录在算什么**。运行方式见各目录 `run.sh`。

**自包含**（2026-06-29）：活跃 example 除 `library/shared` 外不得跨目录引用源码。见 [用例自包含与设备全链约束.md](../docs/engineering/用例自包含与设备全链约束.md)。

## 分层（v1.0 之后主线）

| 路径 | 角色 |
|------|------|
| [stable/](stable/INDEX.md) | **定型交付**：ML-KEM Ops12 + ML-DSA 44/65/87 × aiv/cube |
| [incubating/](incubating/INDEX.md) | 研究中：`exp-<简述>/`；预研代码只写这里 |
| [add_custom/](add_custom/INDEX.md) | CANN/NPU **环境冒烟**（非 PQC 交付） |
| [../ascendc-tests/](../ascendc-tests/INDEX.md) | **实验**：仅 SHA3 / SLH-DSA 相关（其余已进该树 `history/`，不推） |

**不再纳入远程主线**（本地可留；见 [`../docs/notes/v1.0-baseline.md`](../docs/notes/v1.0-baseline.md)）：

- `examples/history/` · `examples/frozen/`
- `graph-tests/`
- `ascendc-tests/history/` · `ascendc-tests/frozen/`

回溯请用 git tag **`v1.0`**。

### 参数组嵌套

| 树 | 路径 |
|----|------|
| **定型交付** | `examples/stable/ml-kem/ml-kem-{512,768,1024}/{aiv,cube}-ntt/stable-*` |
| **定型交付** | `examples/stable/ml-dsa/ml-dsa-{44,65,87}/{aiv,cube}-ntt/stable-*` |
| 预研 | `examples/incubating/...` |

## 维护

新增 `exp-*` → `incubating/`；晋级 → `stable/`。SHA3/SLH 实验 → `ascendc-tests/` 本层；KEM/DSA 探针勿再推主线。
