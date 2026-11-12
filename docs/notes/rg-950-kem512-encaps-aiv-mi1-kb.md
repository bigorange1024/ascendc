# ML-KEM-512 Encaps 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **E512-R-u PASS → P3-S**

---

## 终态一句话

ΣTD₀=**532.126 µs** → **≈394.2 µs**（e2e **+25.9%**）。  
移植 768 Barrett packed basemul VF；`R_U_BASEMUL_VF=1` 默认开。VERIFY PASS。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| **E512-B00** | ΣTD₀=532.126；VERIFY PASS |
| **E512-R-u** | VF=1 Tfull 394.2/394.4/393.5；e2e **+25.93%** vs B00；乘性 Barrett 仅（VF=0）≈523.4（+1.6%）；VERIFY PASS |

证据：`runs/e512-b00-20261109T/` · `runs/e512-r-u-20261109T/`。

下一：Decaps/KeyGen-512 均已 **P3-S** → **Encaps-1024 B00**。
