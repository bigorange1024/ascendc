# Encaps-768 单 AIV 加速 · 战役知识库

**刷新**：2026-11-09 · **R01 微基准 PASS**（brick_micro≈34.4%；尚未挂 Encaps）

---

## 现在在做什么

ΣTD₀=**834.602 µs**。B01：û≈53%，哈希≈30%。R03 basemul VF 对拍失败已收。  
**R01**：本地 `KeccakSinglePermutation` 微基准 vs `PermuteFast`，iters=64：  
`cycles_scalar=146794`，`cycles_vf=96311`，**brick_micro≈34.39% ≥20%**（version=1）。  
**尚未**挂 SampleNTT/FO；导演应裁是否本刀继续挂接（R02）或先收紧。

---

## 实验台账

| 刀 | 结果 | 含义 |
|----|------|------|
| B00 | ΣTD₀=834.602；scalar≈96% | → B01 |
| B01 | û≈53% > 哈希≈30%；need_VF | → R03 |
| R03/b | basemul VF 对拍 FAIL | → R01 |
| **R01 微基准** | **brick_micro≈34.4% PASS** | → 挂接或 R02 |

占刀：约 4/8（导演可裁定微基准是否单记一刀）。

---

## 已证伪

- 最大墙=哈希（B01）  
- 批处理 basemul VF 直挂即绿（R03）  
- GetSystemCycle 微基准用 GM SetValue 不够（须 Local→DataCopy）

---

## 导演下一刀提示

- 微基准 stamp：`runs/r01-micro-20261109T/micro3.txt`  
- 挂 SampleNTT 须可关宏；对拍红先关宏再 FEEDBACK  
- `R03_BASEMUL_VF=0` 保持
