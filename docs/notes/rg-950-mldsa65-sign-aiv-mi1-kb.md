# ML-DSA-65 Sign 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **Sign-65 手段树 EXHAUST → 转 KeyGen-65**

---

## 终态一句话

ΣTD₀=**2133.822 µs** 未达 e2e≥10%。最大墙 **ExpandA≈45%e2e**；VF/缓存/pointwise/hint/H 均退出。  
下一战役：**ML-DSA-65 KeyGen**（后 Verify → 44 → 87）。

---

## 大战序（用户锁定 44/87）

| 序 | 算子 | 状态 |
|----|------|------|
| KEM×3 | Encaps/Decaps/KeyGen | **DONE** |
| 1 | **ML-DSA-65 Sign** | **EXHAUST（未 P3-S）** |
| 2 | DSA-65 KeyGen | **下一开** |
| 3 | DSA-65 Verify | 排队 |
| 4–… | DSA-44 → 87 → KEM 扩参 | 排队 |

---

## 实验台账

| 刀 | 结果 |
|----|------|
| B00 | ΣTD₀=2133.822 |
| B01 | matvec 52.5% |
| R-u | pointwise VF 正确·砖≈0% |
| B02 | ExpandA+mul 85.7% 父墙 |
| R-ub | SHAKE VF 正确·砖≈0% |
| B03 | Â-GM 缓存 e2e **−11.8%** |
| B04 | 第二墙 hint 47.4%（主体已 Wire INTT） |
| R-hint | 结构 FAIL（MakeHint 非主体） |
| H01 | 书面 H_EXHAUST |

---

## 硬教训

- ExpandA 是 Sign 热核；KeccakSingle / Â-GM 缓存 / pointwise Mont 对本载体均无正收益。
- 第二墙 hint 表象下是已优化的 K×INTT；勿再盲挂 hint-only VF。
- 44/87 不插队；Sign 退出后开 KeyGen 保覆盖。
