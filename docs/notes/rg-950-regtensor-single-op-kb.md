# Encaps-768 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **R01 挂接：对拍绿，Δ12 砖块未达标**

---

## 现在在做什么

ΣTD₀=**834.602 µs**。R01 把 `KeccakSinglePermutation` 挂进 SampleNTT 的 Shake128（可关宏 `R01_KECCAK_VF`）。  
**对拍 PASS**；Tfull≈**825.8 µs**（e2e≈**+1.1%**，近噪声）。  
**Δ12（SampleNTT）**：标量 162.8 → VF **164.4 µs**（brick≈**−1%**，未≥20%）。  
微基准 34% **不能**当 Encaps 砖块。远端已恢复 **`R01_KECCAK_VF=0`**。  
导演应按 fail_next：**R01b** 收紧（减 pack/unpack 或挤出批处理）或 **H01**。

---

## 实验台账

| 刀 | 结果 | 含义 |
|----|------|------|
| B00 | ΣTD₀=834.602 | → B01 |
| B01 | û≈53% > 哈希≈30% | → R03 |
| R03/b | basemul VF 对拍 FAIL | → R01 |
| R01 微基准 | brick_micro≈34.4% | → 挂接 |
| **R01 挂接** | VERIFY PASS；Δ12 brick≈−1%；e2e≈1% | → R01b / H01 |

占刀：约 5/8。

### R01 挂接数字

| 项 | 标量 | VF 挂接 |
|----|------|---------|
| Tfull | 834.602 | 825.824 |
| T1（含 init） | 87.762 | 97.307 |
| T2 | 250.581 | 261.667 |
| Δ12 SampleNTT | 162.819 | 164.360 |

证据：`runs/r01-hang-20261109T/`。

---

## 已证伪

- 批处理 basemul VF 直挂（R03）  
- 「微基准≥20% ⇒ Encaps Δ12≥20%」（R01 挂接）  
- 最大墙=哈希（B01）

---

## 导演下一刀提示

- 挂接绿但段墙不降：瓶颈在 **每次 permute 的 pack/unpack** 或 Shake 短消息。  
- R01b：状态常驻 UB、少 PackState，或只加速挤出多 permute；勿盲加 FO。  
- 或切 H01（scalar/Pipe）。`R01_KECCAK_VF`/`R03_BASEMUL_VF` 默认 0。
