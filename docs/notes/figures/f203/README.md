# F203 流程图（外置，不在 TeX 里画）

约定：主文 `docs/notes/F203-ML-KEM-优化方法.tex` **只** `\includegraphics` 嵌入本目录下的
`*.pdf`（或 `*.png`），**不再**用 TikZ 画流程图。

## 怎么改图

任选一种画图工具重绘，导出后**覆盖同名文件**即可，TeX 一般不用改：

| 工具 | 建议导出 | 覆盖目标 |
|------|----------|----------|
| draw.io / diagrams.net | PDF（矢量优先）或 PNG @2x | `fig-*.pdf` / `fig-*.png` |
| Excalidraw / PPT / Keynote | PDF 或 PNG | 同上 |
| Graphviz（当前仓库草稿） | `bash build.sh` | 由 `src/*.dot` 生成 |

当前仓库里的 `src/*.dot` 只是**过渡草稿**，方便先把 TikZ 从正文里拆出去；
正式插图请用 draw.io 等重绘后替换产物。

## 文件对照

| 文件 | 正文 `\label` | 内容 |
|------|---------------|------|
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

## 重建草稿 PDF/PNG

```bash
bash docs/notes/figures/f203/build.sh
```

需要本机已装 `graphviz`（`dot`）。正式重绘图无需跑此脚本。
