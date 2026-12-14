# F203 流程图清单

对应正文：`docs/notes/F203-ML-KEM-优化方法.tex`

| 嵌入文件名（无后缀） | 正文 `\label` | 说明 |
|----------------------|---------------|------|
| `fig-doc-split` | `fig:doc-split` | 910 / 950 文档结构 |
| `fig-910-aiv-e2e` | `fig:910-aiv-e2e` | 单核 AIV 全链调度 |
| `fig-910-o1-launch` | `fig:910-o1-launch` | O1 launch |
| `fig-910-o2-solution-ops-v5_2-opt-marks` | `fig:910-o2-ntt` | **O2 正文用图**（流程 + ①②③ 落点） |
| `fig-910-o3-ub` | `fig:910-o3-ub` | O3 UB 驻留 |
| `fig-910-o4-samplentt` | `fig:910-o4-samplentt` | O4 设备侧采样 |
| `fig-910-o5-compress` | `fig:910-o5-compress` | O5 同核压缩打包 |
| `fig-910-fullchip-flow` | `fig:910-fullchip-flow` | 满核一次 launch |
| `fig-910-cube-flow` | `fig:910-cube-flow` | Cube Tag5T |
| `fig-950-opt-map` | `fig:950-opt-map` | 950 Encaps 总览 |
| `fig-950-arch` | `fig:950-arch` | 950 调用链 |
| `fig-950-batch` | `fig:950-batch` | 950 分请求 |
| `fig-950-launch` | `fig:950-launch` | 950 分段 launch |
| `fig-950-reg` | `fig:950-reg` | 950 寄存器热路径 |
| `fig-950-noise` | `fig:950-noise` | 950 噪声 / Cube |
| `fig-950-ntt` | `fig:950-ntt` | 950 寄存器 NTT |

## 讨论稿（不嵌正文）

| 文件 | 含义 |
|------|------|
| `fig-910-o2-ntt` | 旧 O2 嵌入稿（已由 v5.2 取代） |
| `fig-910-o2-solution-ops-v3` / `v4` / `v5-flow-only` | 风格迭代中间稿 |
| `fig-910-o2-ntt-complete` / `opt-process-classic` | 早期完整/经典对照 |

重建草稿：`bash docs/notes/flowcharts/f203/build.sh`（仅 `draft-src/*.dot`）。
