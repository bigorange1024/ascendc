# ML-KEM-1024 Encaps 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **E1024-R-u PASS → P3-S**

---

## 终态一句话

ΣTD₀=**1210.061 µs** → **≈799.268 µs**（e2e **+33.95%**）。  
移植 Encaps-512 Barrett packed basemul VF；`R_U_BASEMUL_VF=1` 默认开。VERIFY PASS。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| **E1024-B00** | ΣTD₀=1210.061（runs 1210.061/1209.984/1210.185）；VERIFY PASS；史注≈1210.8 |
| **E1024-R-u** | VF=1 Tfull 799.268/799.645/799.219；e2e **+33.95%**；VERIFY PASS |

证据：`runs/e1024-b00-20261109T/` · `runs/e1024-r-u-20261109T/`。

下一：**Decaps-1024 B00**。
