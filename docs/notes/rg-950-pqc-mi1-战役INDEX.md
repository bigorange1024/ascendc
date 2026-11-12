# 950PR 单用例 MI=1 加速 · 大战序 INDEX

**刷新**：2026-11-11 · 单 AIV 大战序 **STOP_SUCCESS**；Cube KEM **EXIT**；DSA-65 **双 AIV ExpandA H1=P3-S**（待 Director FEEDBACK）。  
**日报**：[`rg-950-pqc-mi1-日报-2026-11-09.md`](rg-950-pqc-mi1-日报-2026-11-09.md)  
**后续计划**：[`rg-950-cube-multicore-实验计划.md`](rg-950-cube-multicore-实验计划.md)（cube MI=1 · 多核 ops/s；见 [`rg-950-cube-mi1-kb.md`](rg-950-cube-mi1-kb.md) / [`rg-950-multicore-kb.md`](rg-950-multicore-kb.md)）  
**DSA ExpandA 新战役**：[`rg-950-dsa65-cube-expanda-kb.md`](rg-950-dsa65-cube-expanda-kb.md) · 流程 [`rg-950-dsa65-cube-expanda-实验流程.md`](rg-950-dsa65-cube-expanda-实验流程.md)

目标：e2e≥**10%** / brick≥**20%** · MI=1。

| 族 | 参数 | 算子 | 状态 | 代表 e2e | KB |
|----|------|------|------|----------|-----|
| KEM | 768 | Encaps/Decaps/KeyGen | **P3-S** | ~+31/+29/+40% | 各 kb |
| KEM | 512 | Encaps/Decaps/KeyGen | **P3-S** | +25.9/+24.9/+35.3% | 各 `kem512-*-kb` |
| KEM | 1024 | Encaps/Decaps/KeyGen | **P3-S** | +34.0/+32.6/+39.8% | 各 `kem1024-*-kb` |
| DSA | 65/44/87 | Sign/KeyGen/Verify | **EXHAUST** | — | 各 kb |

主手段：Barrett packed basemul VF（`*_R_U_BASEMUL_VF=1`）；禁 Mont drop-in。
