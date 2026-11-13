# 流程图专用目录

本目录**只存放**技术总结 / 论文体文档里的流程图资产，不与正文 `.tex` 混写。

## 布局

```
docs/notes/flowcharts/
├── README.md            ← 本说明
├── STYLE.md             ← 画法 + 样式语义（锁定）
├── PALETTE.md           ← HEX 色表（锁定）
├── legend-locked.png    ← 图例速览
└── f203/                ← F203-ML-KEM-优化方法 用图
    ├── README.md
    ├── fig-*.pdf / .png
    └── draft-src/       ← 占位草稿，非正式终稿
```

以后若 F204 等也要外置图，并列加子目录即可，例如 `flowcharts/f204/`。

## 与 TeX 的关系

- 正文只 `\includegraphics`，**不在 TeX 里画流程图**。
- 编译 cwd 为 `docs/notes/`（`scripts/xelatex-clean.sh`），图路径由 `\graphicspath` 指向本树。
- 重绘后：**覆盖同名 `fig-*.pdf`（或 png）**，一般不用改 `.tex`。

## 画法（对齐 Ascend 图例 + 框内 API 流）

见 **[STYLE.md](STYLE.md)** + **[PALETTE.md](PALETTE.md)** + 参考图 [`ref/ascend-aic-aiv-arch.png`](ref/ascend-aic-aiv-arch.png)：

- **大框** = 硬件单元：存储（蓝）/ 计算（绿）/ 搬运（黄）  
- **小白框** = 框内 API，串联成计算任务（不用小色块代替整个 Vector/Cube）  
- **箭头**：数据流（黑实线）/ 指令流（橙虚线+菱形端）  
- 旧路径对照可用扩展红，不得侵占基类色  
- 改图例必须改 STYLE/PALETTE 并重画，禁止单图临时换色
