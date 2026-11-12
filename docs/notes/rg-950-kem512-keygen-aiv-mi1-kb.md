# ML-KEM-512 KeyGen 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **K512-R-u PASS → P3-S**

---

## 终态一句话

ΣTD₀=**286.954 µs** → **≈185.668 µs**（e2e **+35.30%**）。  
移植 Encaps-512 / KeyGen-768 Barrett packed basemul VF；`K_R_U_BASEMUL_VF=1` 默认开。VERIFY PASS。

---

## 实验台账

| 刀 | 结果 |
|----|------|
| **K512-B00** | ΣTD₀=286.954（runs 286.954/287.056/286.579）；VERIFY PASS；史注≈287.29 |
| **K512-R-u** | VF=1 Tfull 185.668/185.604/185.802；e2e **+35.30%** vs B00；VERIFY PASS（`KEM_KEYGEN_VERIFY=1`） |

证据：`runs/k512-b00-20261109T/` · `runs/k512-r-u-20261109T/`。

禁区：Mont drop-in；盲开 R_U 当基线。

下一：**Encaps-1024 B00**（再 Decaps/KeyGen-1024）。
