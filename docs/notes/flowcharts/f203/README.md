# F203 流程图清单

对应正文：`docs/notes/F203-ML-KEM-优化方法.tex`

| 嵌入文件名（无后缀） | 正文 `\label` | 说明 |
|----------------------|---------------|------|
| `fig-doc-split` | `fig:doc-split` | 910 / 950 文档结构 |
| `fig-910-aiv-e2e` | `fig:910-aiv-e2e` | 单核 AIV 全链调度 |
| `fig-910-o1-launch` | `fig:910-o1-launch` | O1 launch 对比 |
| `fig-910-o2-ntt` | `fig:910-o2-ntt` | O2 Gather + Butterfly |
| `fig-910-o3-ub` | `fig:910-o3-ub` | O3 UB 驻留 |
| `fig-910-fullchip-flow` | `fig:910-fullchip-flow` | 满核一次 launch |
| `fig-910-cube-flow` | `fig:910-cube-flow` | Cube Tag5T |
| `fig-950-arch` | `fig:950-arch` | 950 调用链 |
| `fig-950-batch` | `fig:950-batch` | 950 分请求 |
| `fig-950-reg` | `fig:950-reg` | 950 寄存器热路径 |

当前目录下的 PDF/PNG 仅为占位草稿；正式图定画法后再替换。
`draft-src/` 里是 Graphviz `.dot`，可删可留，**不是**终稿要求。

## 风格确认稿

- `fig-910-o2-ntt-complete.png/.pdf`：O2 完整流程（大框+白 API），供确认画风；确认后可覆盖正式 `fig-910-o2-ntt`。
