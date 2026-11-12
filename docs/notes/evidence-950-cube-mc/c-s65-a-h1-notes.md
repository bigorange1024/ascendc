# C-S65-A-H1 上机笔记

**日期**：2026-11-10 → 11  
**verdict**：P3-S（见 `c-s65-a-h1-summary.txt`）

## 尝试轨迹

| 轮 | 结果 | 备注 |
|----|------|------|
| attempt1 | BLOCKED | Â 对拍 FAIL：off=15352 poison `0xA5`；sig mismatch。见 `c-s65-a-h1-attempt1-blocked.txt` |
| lean rebuild #1（整 workspace flush） | 仍 BLOCKED | AIV1 半区 exact；仅 AIV0 末 2×int32 仍毒（可复现） |
| lean3（drain + OnePoly 修补） | **PASS / P3-S** | VERIFY + Â 30720B OK；3×msprof 完成 |

## 性能（对 B00d）

- B00d median 2375.273 µs → H1 median 2009.291 µs
- e2e_gain **15.41%**（门禁 P3-S ≥10%）
- brick_single 767.661 → brick_dual 401.679；reduction **47.67%**（≥40%）
- split_efficiency 0.953

## 约束遵守

- NPU-only；CPU twin / SIM 跳过（用户令）
- lean：复用 session hosta + B00d deva；只编 dual
- 未进 H2/44/87；未改生产默认 Host-Â
