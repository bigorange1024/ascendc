# Cube MI=1 加速 · 战役知识库

**刷新**：2026-11-11 · KEM 双 AIV **EXIT** · DSA-65 ExpandA 双 AIV **H1=P3-S**（新战役，见下）

---

## 状态

Cube KEM 三参数组双 AIV SampleNTT 已完成（8/9 P3-S；Decaps-512 KEEP_PARTIAL）→ **EXIT**。  
DSA-cube 旧结案 `EXHAUST_NO_NEW_EXPANDA`（单 AIV 微优化死路，见 `evidence-950-cube-mc/c-dsa-cube-exhaust.md`）**仍然有效**。  
**新假设已上机**：双 AIV 行分片 ExpandA → 战役 [`rg-950-dsa65-cube-expanda-kb.md`](rg-950-dsa65-cube-expanda-kb.md) · **C-S65-A-H1 = P3-S（e2e +15.41% vs B00d）**。  
**生产路径**：Cube Sign/Verify 已统一 **设备 ExpandA**（禁 Host-Â）；950 lean 重测 **DONE**（[`F204-950PR`](F204-ML-DSA-cube-ExpandA-950PR重测计划.md) · stamp `20261111T111507Z` · N=28）。停等 Director：是否 H2 / 扩优化刀。

---

## 台账

| 组 | Encaps | Decaps | KeyGen |
|----|--------|--------|--------|
| 768 | P3-S +22.6% | P3-S +12.5% | P3-S +21.5% |
| 512 | P3-S +11.5% | KEEP_PARTIAL +5.6% | P3-S +17.7% |
| 1024 | P3-S +21.0% | P3-S +13.8% | P3-S +27.2% |

杠杆：FO/G → SyncAll → 双 AIV SampleNTT。

### DSA-65 ExpandA（旁路新战役）

| 刀 | verdict |
|----|---------|
| B00 / P01 / B00d | DONE / PASS_PRE_GATE / GO_H1 |
| **H1 dual-AIV** | **P3-S** · +15.41% e2e vs B00d · brick −47.67% |
