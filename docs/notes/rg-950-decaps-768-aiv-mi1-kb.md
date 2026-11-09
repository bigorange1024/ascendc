# Decaps-768 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **D-B00 完成**（ΣTD₀ 已锁）

---

## 现在在做什么

Encaps-768 已 **STOP_SUCCESS**。本战役：**Decaps-768 · aiv-ntt · MI=1**，目标 e2e≥**10%** / brick≥**20%**。  
**ΣTD₀=1075.347 µs**（三跑中位；旁注史 lean 1076.0）。下一刀 **D-B01** 切开热段选墙。

路径：`.../stable-fips203-mlkem-kem-decaps-aiv-ntt-k3`

---

## KEM → DSA 大战序

| 序 | 算子 | 状态 |
|----|------|------|
| 1 | Encaps-768 | **DONE · P3-S**（e2e≈+31%） |
| 2 | **Decaps-768** | **D-B00 完 → D-B01** |
| 3 | KeyGen-768 | 排队 |
| — | ML-DSA | KEM 三算子均退出后再开 |

---

## 实验台账

| 刀 | 结果 | 含义 |
|----|------|------|
| **D-B00** | ΣTD₀=**1075.347**；VERIFY PASS；aiv_scalar≈0.957 | → D-B01 |

### D-B00 数字

| 项 | 值 |
|----|-----|
| Tfull×3 | 1075.347 / 1074.637 / 1076.502 |
| ΣTD₀（中位） | **1075.347 µs** |
| aiv_scalar_ratio | ≈**0.957** |
| aiv_vec_ratio | ≈**0.019** |
| 功能 | K max=0 PASS |

证据：`runs/d-b00-20261109T/`。

---

## 导演下一刀提示

- 算法段 msprof 不可分 → D-B01 用可关早退探针切开（Decrypt / FO·重加密 / û·basemul / 哈希）。  
- Encaps R-u Barrett VF 可移植，**须本核对拍**后再当主优化。  
- 禁提前跳 VF；禁空机时。
