# F204 流程图清单

对应正文：`docs/notes/F204-ML-DSA-优化方法.tex`

| 嵌入文件名（无后缀） | 说明 |
|----------------------|------|
| `fig-doc-split` | 910 / 950 分章 |
| `fig-910-aiv-e2e` | 单核 AIV Sign 全链（含拒采回边） |
| `fig-910-o1-launch` | O1：一次 launch |
| `fig-910-o2-ntt` | O2：Gather 向量变换 |
| `fig-910-reject` | O5：拒采满墙 |
| `fig-910-shard` | 多核单用例分片 |
| `fig-910-expanda` | 设备 ExpandA vs Host 预扩 |
| `fig-950-fork` | 950 stable-port / batch 分叉 |
| `fig-950-port` | 950 继承 910 栈后的主读表 |
| `fig-950-batch` | 950 independent\_batch |
| `fig-950-sign` | 950 batch 上 Sign 热路径 |

重建：`bash docs/notes/flowcharts/f204/build.sh`
