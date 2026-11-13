# 流程图专用目录

本目录**只存放**技术总结 / 论文体文档里的流程图资产，不与正文 `.tex` 混写。

## 布局

```
docs/notes/flowcharts/
├── README.md          ← 本说明
└── f203/              ← F203-ML-KEM-优化方法 用图
    ├── README.md      ← 图号清单与嵌入文件名
    ├── fig-*.pdf      ← TeX 实际嵌入（优先 PDF）
    ├── fig-*.png      ← 预览 / 备用
    └── draft-src/     ← 可选草稿源（非正式终稿）
```

以后若 F204 等也要外置图，并列加子目录即可，例如 `flowcharts/f204/`。

## 与 TeX 的关系

- 正文只 `\includegraphics`，**不在 TeX 里画流程图**。
- 编译 cwd 为 `docs/notes/`（`scripts/xelatex-clean.sh`），图路径由 `\graphicspath` 指向本树。
- 重绘后：**覆盖同名 `fig-*.pdf`（或 png）**，一般不用改 `.tex`。

## 画法

见 **[STYLE.md](STYLE.md)**（讨论稿）：

**具体组件作节点 → 箭头表示数据流 / 任务流 → 旁注文字解释。**

工具未锁死；定稿后覆盖各文目录下同名 `fig-*.pdf`。
