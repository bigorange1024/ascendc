# 2026-10-30 · Ascend 950 批处理高吞吐原型 · thirdparty 归档

关键字：**ascend950-pqc-batch** · 第三方授权 · **未迁交付** · 批处理流水 · 待 950 复现

## 做了什么

将原作者提供的 `PQC.zip` 解压后收录于：

[`thirdparty/ascend950-pqc-batch/`](../../thirdparty/ascend950-pqc-batch/)

| 子路径 | 内容 |
|--------|------|
| `README.md` / `ORIGIN.md` | 归档说明、授权、与本仓关系 |
| `docs/` | 技术说明 PDF/DOCX、pptx |
| `dist/PQC.zip` + `SHA256SUMS` | 原始包快照 |
| `Ascend-PQC/` | 上游可运行树（ML-KEM / ML-DSA） |

## 口径

- **仅 thirdparty 清晰归档**；`.gitignore` 仍忽略 `/thirdparty/`，**未入库交付**。  
- 原作者已授权可作为交付物；正式迁交付另开。  
- 定位：补充本仓未覆盖的 **批处理流水化高吞吐**；与 910B3 单请求/分片主线正交。

## 后续

申请 Ascend 950 远程机 → 按上游 `Ascend-PQC/README.md` 复现与分析。
