# ML-DSA-44 Sign 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **Sign-44 手段树 EXHAUST → 转 KeyGen-44**

---

## 终态一句话

ΣTD₀=**3278.293 µs** 未达 e2e≥10%。最大墙 **chal_z_hint≈65%e2e**（双峰 z≈w0，Wire-INTT 已在）；pointwise VF 负收益；H 无可删安全屏障。  
下一战役：**ML-DSA-44 KeyGen**（后 Verify → 87）。

---

## 大战序

| 序 | 状态 |
|----|------|
| DSA-65 ×3 | **EXHAUST** |
| 1 | **Sign-44** | **EXHAUST（未 P3-S）** |
| 2 | KeyGen-44 | **下一开** |
| 3 | Verify-44 | 排队 |
| — | 87 | 排队 |

---

## 实验台账

| 刀 | 结果 |
|----|------|
| B00 | ΣTD₀=3278.293 |
| B01 | chal_z_hint 64.7%（≠65 ExpandA） |
| B02 | w0≈29.5% · z≈27.5% |
| R-u | pointwise VF 正确·e2e **−2.4%** |
| H01 | **书面 H_EXHAUST**（InttAdd/Sub 中段屏障依赖 SetValue→Add/Sub→Reduce32；无可证多余同 pipe 单删） |

---

## 硬教训

- 44 墙序≠65；勿盲复用 ExpandA 手段。
- 双峰主体已是 Wire-INTT；pointwise SetValue/GetValue VF 无正收益。
- Sign 退出后开 KeyGen 保覆盖；87 不插队。

---

## RG

`docs/specs/reasoning-graphs/rg-950-mldsa44-sign-aiv-mi1.yaml`
