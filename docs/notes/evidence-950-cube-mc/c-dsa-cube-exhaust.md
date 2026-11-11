# C-DSA-cube · 书面 EXHAUST（无新 ExpandA）

**日期**：2026-11-10（原稿）· **补注 2026-11-11**  
**依据**：`rg-950-cube-multicore-实验计划.md` — DSA-cube 开刀前提是 **新 ExpandA（或 44 新墙）假设**；禁盲复用 aiv ExpandA 死路。

## 判定（原稿 · 仍约束「单 AIV 死路」）
- AIV DSA-65/44/87 Sign·KeyGen·Verify 已 **EXHAUST_expandA_known_dead_ends**。
- 当时战役 **未产生** 可移植到 cube MIX 的新 ExpandA / 行块并行假设。
- 因此 **C-DSA65-B00 及后续** 在无新假设时：**不开刀** → **EXHAUST_NO_NEW_EXPANDA**。

## 补注（2026-11-11 · 新假设已落地）
其后独立战役 **C-S65-A-***（双 AIV 行分片 ExpandA）已书面假设并上机：  
[`rg-950-dsa65-cube-expanda-kb.md`](../rg-950-dsa65-cube-expanda-kb.md) · **H1=P3-S**。  
本文件 **不撤销**「禁重开单 AIV VF/Â 缓存死路」；仅说明 **多 AIV 切 ExpandA** 已作为新假设跑通，续开 44/87/H2 须 Director 复批。

## 退出条件
- 单 AIV ExpandA 微优化：仍按本文件 EXHAUST。  
- 多 AIV ExpandA：见 C-S65-A KB。  
- **生产**：Cube Sign/Verify（44/65/87）已统一设备 ExpandA；950/910 lean 重测 DONE（F204）。
